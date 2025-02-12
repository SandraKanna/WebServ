/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpServer.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:05:06 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/12 14:39:20 by pdeson           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpServer.hpp"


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

	initializeSockets();
}

void HttpServer::stop() {
	_running = false;
	if (_epoll_fd != -1) {
		close(_epoll_fd);
		_epoll_fd = -1;
	}
	for (size_t i = 0; i < _server_fds.size(); ++i) {
		if (_server_fds[i] != -1) {
			close(_server_fds[i]);
			_server_fds[i] = -1;
		}
	}
	std::cerr << std::endl << YELLOW << "Server is stopped properly" << DEFAULT << std::endl;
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
	// Creation d'une liste de ports OK
	std::vector<u_int16_t> portsOK;
	
	// Créer l'instance d'Epoll
	_epoll_fd = epoll_create(_Config.getInt("MAX_EVENTS"));
	if (_epoll_fd < 0) {
		throw ServerException("Failed to create Epoll");
	}
	// Create one socket per port
	for (size_t i = 0; i < _Config.getPorts().size(); ++i) {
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
		address.sin_port = htons(_Config.getPorts()[i]);
		portsOK.push_back(_Config.getPorts()[i]);
		if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
			std::cerr << "Error: " << strerror(errno) << " on port " << _Config.getPorts()[i] << std::endl;
			close(server_fd);
			portsOK.pop_back();
			continue; // ignorer les ports qui ne sont pas disponibles et traiter le suivant
		}

		if (listen(server_fd, _Config.getInt("MAX_CONNECTIONS")) < 0)
			throw ServerException("Failed to start listening on the Socket");

		// Ajouter le socket serveur au poll
		addToEpoll(server_fd, EPOLLIN);
		_server_fds.push_back(server_fd);
		
	}
	_Config.setPorts(portsOK);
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
	std::cout << GREEN << "Server is started on the port ";
	for (size_t i = 0; i < _Config.getPorts().size(); ++i) {
		std::cout << _Config.getPorts()[i] << " ";
	}
	std::cout << DEFAULT << std::endl;

	while (_running)
		handleEvents();
}

void HttpServer::handleEvents() {
	struct epoll_event events[_Config.getInt("MAX_EVENTS")];
	int nfds = epoll_wait(_epoll_fd, events, _Config.getInt("MAX_EVENTS"), -1);
	if (nfds < 0 && &signal == 0)
		throw ServerException("Error during Epoll_wait");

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
	char buffer[_Config.getInt("MAX_REQUEST_SIZE")];
	bool close_connection = false;

	for (;;) {
		memset(buffer, 0, _Config.getInt("MAX_REQUEST_SIZE"));
		ssize_t bytes = recv(fd, buffer, _Config.getInt("MAX_REQUEST_SIZE") - 1, 0);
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

		_client_data[fd].read_buffer.append(buffer, bytes);

		if (_client_data[fd].read_buffer.find("\r\n\r\n") != std::string::npos) {
			ClientRequest Client(_client_data[fd].read_buffer);

			std::clog << CYAN << "\n============== Debug: Parsing HTTP request ====================" << std::endl;
			std::clog << "Method: " << Client.getMethod() << std::endl;
			std::clog << "Path: " << Client.getPath() << std::endl;
			std::clog << "Version: " << Client.getVersion() << std::endl;
			std::clog << "Headers:" << std::endl;
			MapString headers = Client.getHeaders();
			for (MapString::const_iterator it = headers.begin(); it != headers.end(); ++it) {
				std::clog << "  " << it->first << ": ";
				std::vector<std::string> values = it->second;
				for (size_t i = 0; i < values.size(); ++i) {
					std::clog << values[i];
					if (i != values.size() - 1)
						std::clog << ", ";
				}
				std::clog << std::endl;
			}
			// std::clog << "Body:" << std::endl << Client.getBody() << std::endl;
			std::clog << "================================================================\n" << DEFAULT << std::endl;
			ClientRequest ClientValidated(Client, _Config);
			std::cerr << BLUE << "Debug: Client request validated" << DEFAULT << std::endl;
			MapString currentRequestParams;
			currentRequestParams["Method"].push_back(ClientValidated.getMethod());
			currentRequestParams["Path"].push_back(ClientValidated.getPath());
			currentRequestParams["Version"].push_back(ClientValidated.getVersion());
			
			MapString newHeaders = ClientValidated.getHeaders();
			for (MapString::const_iterator it = newHeaders.begin(); it != newHeaders.end(); ++it) {
				std::clog << "  " << it->first << ": ";
				std::vector<std::string> values = it->second;
				for (size_t i = 0; i < values.size(); ++i) {
					currentRequestParams[it->first].push_back(values[i]);
				}
			}
			currentRequestParams["Body"].push_back(ClientValidated.getBody());
			
			HttpResponse response(_Config, currentRequestParams, "./siteWebCss");
			
			std::cerr << "Debug: Response for " << ClientValidated.getMethod() << " request to " << ClientValidated.getPath() << ":\n";
			std::istringstream iss(response.getResponse());
			std::string line;
			int count = 0;
			while (std::getline(iss, line) && count < 15) {
				std::cerr << line << std::endl;
				++count;
			}
			std::cerr << "\n[continues...]" << std::endl;

			queueResponse(fd, response.getResponse());
			_client_data[fd].read_buffer.clear();
		}
	}

	if (close_connection) {
		removeClient(fd);
		return;
	}
}

void HttpServer::handleClientWrite(int fd) {
	ClientData &client = _client_data[fd];
	// Limiter la quantite de bytes a envoyer
	const size_t PACKET_SIZE = _Config.getInt("MAX_PACKET_SIZE");
	while (!client.write_queue.empty()) {
		std::string &data = client.write_queue.front();
		while (!data.empty()) { // Tant qu'il reste des donnees a envoyer
			size_t to_send = std::min(data.length(), PACKET_SIZE);
			ssize_t bytes = send(fd, data.c_str(), to_send, 0);
			if (bytes < 0) {
				if (errno == EWOULDBLOCK || errno == EAGAIN)
					return; //Rien de grave, on reviendra plus tard
				removeClient(fd);
				return;
			}
			if (bytes == 0) { // La connexion a ete fermee par le client
				removeClient(fd);
				return;
			}
			data.erase(0, bytes); // On supprime les bytes envoyes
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

void HttpServer::removeClient(int fd) {
	epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, fd, NULL);
	_client_data.erase(fd);
	close(fd);
}
