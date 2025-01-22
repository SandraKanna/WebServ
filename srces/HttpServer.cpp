/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpServer.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:05:06 by pdeson            #+#    #+#             */
/*   Updated: 2025/01/22 12:06:27 by pdeson           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../headers/HttpServer.hpp"

class ServerException : public std::exception {
public:
    ServerException(const char* message) : _message(message) {}
    virtual ~ServerException() throw() {}
    virtual const char* what() const throw() { return _message; }
private:
    const char* _message;
};

HttpServer::HttpServer(int port) 
    : _server_fd(-1)
    , _epoll_fd(-1)
    , _port(port)
    , _running(false)
{
    initializeSocket();
}

HttpServer::~HttpServer() {
    std::map<int, ClientData>::iterator it = _client_data.begin();
    while (it != _client_data.end()) {
        close(it->first);
        ++it;
    }
    if (_epoll_fd != -1)
        close(_epoll_fd);
    if (_server_fd != -1)
        close(_server_fd);
}

void HttpServer::initializeSocket() {
    // Créer l'instance d'Epoll
    _epoll_fd = epoll_create(MAX_EVENTS);
    if (_epoll_fd < 0) {
        throw ServerException("Échec de la création de l'epoll");
    }
    _server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (_server_fd < 0) {
        throw ServerException("Échec de la création du socket");
    }

    // Configuration mode non bloquant
    int flags = fcntl(_server_fd, F_GETFL, 0);
    if (flags == -1)
        throw ServerException("Échec de l'obtention des flags du socket");
    if (fcntl(_server_fd, F_SETFL, flags | O_NONBLOCK) == -1)
        throw ServerException("Échec de la configuration non-bloquante");
    
    int opt = 1;
    if (setsockopt(_server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
        throw ServerException("Échec de la configuration du socket");

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(_port);

    if (bind(_server_fd, (struct sockaddr*)&address, sizeof(address)) < 0)
        throw ServerException("Échec du bind");

    if (listen(_server_fd, SOMAXCONN) < 0)
        throw ServerException("Échec de l'écoute");

    // Ajouter le socket serveur au poll
    addToEpoll(_server_fd, EPOLLIN);
}

void HttpServer::addToEpoll(int fd, int events) {
    struct epoll_event ev;
    ev.events = events;
    ev.data.fd = fd;
    if (epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, fd, &ev) < 0)
        throw ServerException("Échec de l'ajout du socket à l'epoll");
}

void HttpServer::modifyEpollEvents(int fd, int events) {
    struct epoll_event ev;
    ev.events = events;
    ev.data.fd = fd;
    if (epoll_ctl(_epoll_fd, EPOLL_CTL_MOD, fd, &ev) < 0)
        throw ServerException("Échec de la modification des événements de l'epoll");
}

void HttpServer::start() {
    _running = true;
    std::cout << "Serveur démarré sur le port " << _port << std::endl;

    while (_running)
        handleEvents();
}

void HttpServer::handleEvents() {
    struct epoll_event events[MAX_EVENTS];
    int nfds = epoll_wait(_epoll_fd, events, MAX_EVENTS, -1);
    if (nfds < 0) {
        throw ServerException("Erreur durant epoll_wait");
    }

    for (int i = 0; i < nfds; ++i) {
        if (events[i].data.fd == _server_fd) {
            acceptClient();
            continue;
        }
        if (events[i].events & EPOLLIN)
            handleClientRead(events[i].data.fd);

        if (events[i].events & EPOLLOUT)
            handleClientWrite(events[i].data.fd);

        if (events[i].events & (EPOLLERR | EPOLLHUP))
            removeClient(events[i].data.fd);
    }
}

void HttpServer::acceptClient() {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    int client_fd = accept(_server_fd, (struct sockaddr*)&client_addr, &client_len);
    if (client_fd < 0) {
        if (errno != EWOULDBLOCK && errno != EAGAIN) {
            throw ServerException("Erreur lors de l'accept");
        }
        return;
    }

    // Configurer le socket client en mode non bloquant
    int flags = fcntl(client_fd, F_GETFL, 0);
    if (flags == -1) {
        close(client_fd);
        throw ServerException("Échec de l'obtention des flags du socket client");
    }
    if (fcntl(client_fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        close(client_fd);
        throw ServerException("Échec de la configuration non-bloquante du socket client");
    }

    addToEpoll(client_fd, EPOLLIN | EPOLLET);
    _client_data[client_fd] = ClientData();
}

void HttpServer::handleClientRead(int fd) {
    char buffer[BUFFER_SIZE];
    bool close_connection = false;

    for (;;) {
        memset(buffer, 0, BUFFER_SIZE);
        ssize_t bytes = recv(fd, buffer, BUFFER_SIZE - 1, 0);
        if (bytes < 0) {
            if (errno != EWOULDBLOCK && errno != EAGAIN) {
                close_connection = true;
            }
            break;
        }
        else if (bytes == 0) {
            close_connection = true;
            break;
        }
        std::cout << "Received: [" << buffer << "]" << std::endl;
        _client_data[fd].read_buffer.append(buffer, bytes);
    }
    if (close_connection) {
        removeClient(fd);
        return;
    }

    // Vérifier si nous avons reçu une requête HTTP complète
    if (_client_data[fd].read_buffer.find("\r\n\r\n") != std::string::npos) {
        std::string content = "<html><body><h1>Bonjour depuis le serveur WebServ de la DreamTeam!</h1></body></html>";
        queueResponse(fd, createHttpResponse(content));
    }
}

void HttpServer::handleClientWrite(int fd) {
    ClientData &client = _client_data[fd];

    while (!client.write_queue.empty()) {
        std::string &data = client.write_queue.front();
        ssize_t bytes = send(fd, data.c_str(), data.length(), 0);
        if (bytes < 0) {
            if (errno != EWOULDBLOCK || errno != EAGAIN)
                return;
            removeClient(fd);
            return;
        }
        if (static_cast<size_t>(bytes) < data.length()) {
            data = data.substr(bytes);
            return;
        }

        client.write_queue.pop();
    }
    // Plus rien a ecrire, revenir en mode lecture
    client.has_pending_writes = false;
    modifyEpollEvents(fd, EPOLLIN | EPOLLET);
}

void HttpServer::queueResponse(int fd, const std::string &response) {
    ClientData &client = _client_data[fd];
    client.write_queue.push(response);
    
    if (!client.has_pending_writes) {
        client.has_pending_writes = true;
        modifyEpollEvents(fd, EPOLLIN | EPOLLOUT | EPOLLET);
    }
}

std::string HttpServer::createHttpResponse(const std::string &content) {
    std::string response;
    response.append("HTTP/1.1 200 OK\r\n");
    response.append("Content-Type: text/html\r\n");
    response.append("Content-Length: ");
    
    char length[32];
    sprintf(length, "%lu", content.length());
    response.append(length);
    response.append("\r\n\r\n");
    response.append(content);
    return response;
}

void HttpServer::removeClient(int fd) {
    epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, fd, NULL);
    _client_data.erase(fd);
    close(fd);
}
