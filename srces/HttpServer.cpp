/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpServer.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:05:06 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/04 23:06:11 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../headers/HttpServer.hpp"
#include "../headers/HttpRequest.hpp"

class ServerException : public std::exception {
public:
    ServerException(const char* message) : _message(message) {}
    virtual ~ServerException() throw() {}
    virtual const char* what() const throw() { return _message; }
private:
    const char* _message;
};

HttpServer::HttpServer(const ValidateConfig &Config) 
    : _Config(Config)
    , _epoll_fd(-1)
    , _running(false) {

    _ports = _Config.getIntList("PORTS");
    initializeSockets();
}

HttpServer::~HttpServer() {
    std::map<int, ClientData>::iterator it = _client_data.begin();
    while (it != _client_data.end()) {
        close(it->first);
        ++it;
    }
    
    if (_epoll_fd != -1)
        close(_epoll_fd);
    
    // Close all the sockets servers
    for (size_t i = 0; i < _server_fds.size(); ++i) {
        if (_server_fds[i] != -1)
            close(_server_fds[i]);
    }
}

void HttpServer::initializeSockets() {
    // Créer l'instance d'Epoll
    _epoll_fd = epoll_create(MAX_EVENTS);
    if (_epoll_fd < 0) {
        throw ServerException("Failed to create Epoll");
    }
    // Create one socket per port
    for (size_t i = 0; i < _ports.size(); ++i) {
        int server_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (server_fd < 0) {
            throw ServerException("Failed to create Socket");
        }
        
        // Configuration mode non bloquant
        int flags = fcntl(server_fd, F_GETFL, 0);
        if (flags == -1)
            throw ServerException("Failed to obtain flags of Socket");
        if (fcntl(server_fd, F_SETFL, flags | O_NONBLOCK) == -1)
            throw ServerException("Failed to config on non-blocking mode");
        
        int opt = 1;
        if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
            throw ServerException("Failed to config the Socket");

        struct sockaddr_in address;
        memset(&address, 0, sizeof(address));
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = INADDR_ANY;
        address.sin_port = htons(_ports[i]);

        if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
            std::cerr << "Error: " << strerror(errno) << std::endl;
            close(server_fd);
            throw ServerException("Failed to bind the Socket");
        }

        if (listen(server_fd, SOMAXCONN) < 0)
            throw ServerException("Failed to start listening on the Socket");

        // Ajouter le socket serveur au poll
        addToEpoll(server_fd, EPOLLIN);
        _server_fds.push_back(server_fd);
        
    }
}

void HttpServer::addToEpoll(int fd, int events) {
    struct epoll_event ev;
    ev.events = events;
    ev.data.fd = fd;
    if (epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, fd, &ev) < 0)
        throw ServerException("Failed to add the socket to Epoll");
}

void HttpServer::modifyEpollEvents(int fd, int events) {
    struct epoll_event ev;
    ev.events = events;
    ev.data.fd = fd;
    if (epoll_ctl(_epoll_fd, EPOLL_CTL_MOD, fd, &ev) < 0)
        throw ServerException("Failed to modify the events of the Epoll");
}

void HttpServer::start() {
    _running = true;
    std::cout << "Server is started on the port ";
    for (size_t i = 0; i < _ports.size(); ++i) {
        std::cout << _ports[i] << " ";
    }
    std::cout << std::endl;

    while (_running)
        handleEvents();
}

void HttpServer::handleEvents() {
    struct epoll_event events[MAX_EVENTS];
    int nfds = epoll_wait(_epoll_fd, events, MAX_EVENTS, -1);
    if (nfds < 0) {
        throw ServerException("Error during Epoll_wait");
    }

    for (int i = 0; i < nfds; ++i) {
        bool is_server_socket = false;
        for (size_t j = 0; j < _server_fds.size(); ++j) {
            if (events[i].data.fd == _server_fds[j]) {
                acceptClient(events[i].data.fd);
                is_server_socket = true;
                break;
            }
        }
        
        if (is_server_socket)
            continue;
            
        if (events[i].events & EPOLLIN)
            handleClientRead(events[i].data.fd);

        if (events[i].events & EPOLLOUT)
            handleClientWrite(events[i].data.fd);

        if (events[i].events & (EPOLLERR | EPOLLHUP))
            removeClient(events[i].data.fd);
    }
}

void HttpServer::acceptClient(int server_fd) {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
    if (client_fd < 0) {
        if (errno != EWOULDBLOCK && errno != EAGAIN) {
            throw ServerException("Error when doing Accept");
        }
        return;
    }

    // Configurer le socket client en mode non bloquant
    int flags = fcntl(client_fd, F_GETFL, 0);
    if (flags == -1) {
        close(client_fd);
        throw ServerException("Failed to obtain the client-Socket's flag");
    }
    if (fcntl(client_fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        close(client_fd);
        throw ServerException("Failed when configuring the non-blocking mode for the client's Socket");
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
        // Appelle la fonction de parsing
        HttpRequest request = parseHttpRequest(buffer);
        
        // Affiche les résultats
        std::cout << "==================================" << std::endl \
            << "Parsing de la requête HTTP:" << std::endl;
        std::cout << "Method: " << request.method << std::endl;
        std::cout << "Path: " << request.path << std::endl;
        std::cout << "Version: " << request.version << std::endl;

        std::cout << "Headers:\n";
        for (std::map<std::string, std::string>::const_iterator it = request.headers.begin(); it != request.headers.end(); ++it) {
            std::cout << "  " << it->first << ": " << it->second << std::endl;
        }

        std::cout << "Body:\n" << request.body << std::endl \
            << "======================================" << std::endl;

        _client_data[fd].read_buffer.append(buffer, bytes);
    }
    if (close_connection) {
        removeClient(fd);
        return;
    }

    // Vérifier si nous avons reçu une requête HTTP complète
    if (_client_data[fd].read_buffer.find("\r\n\r\n") != std::string::npos) {
        // std::string content = "<html><body><h1>Hello from the server WebServ of the DreamTeam!</h1></body></html>";
        std::ifstream file("./siteWebCss/index.html");
        std::string content;
        
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                content += line + "\n";
            }
            file.close();
        } else {
            std::cout << "Failed to open index.html" << std::endl;
        }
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
