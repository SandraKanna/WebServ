/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpServer.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: Invalid date        by                   #+#    #+#             */
/*   Updated: 2025/02/17 16:59:28 by pdeson           ###   ########.fr       */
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
	cleanupSSL();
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
	std::vector<u_int16_t> SSLportsOK;
	
	// Créer l'instance d'Epoll
	_epoll_fd = epoll_create(_Config.getInt("MAX_EVENTS"));
	if (_epoll_fd < 0) {
		throw ServerException("Failed to create Epoll");
	}

	// Create the sockets for non-SSL ports
	for (size_t i = 0; i < _Config.getPorts().size(); ++i) {
		u_int16_t port = _Config.getPorts()[i];
		initializeSockets(port, false, portsOK);
	}
	// Create the sockets for SSL ports if ENABLE_SSL is set to true
	if (_Config.getString("ENABLE_SSL") == "true") {
		for (size_t i = 0; i < _Config.getSSLPorts().size(); ++i) {
			u_int16_t SSLport = _Config.getSSLPorts()[i];
			
			initializeSockets(SSLport, true, SSLportsOK);
		}
	}
	// Verification si au moins un port est disponible
	if (portsOK.empty() && SSLportsOK.empty())
		throw ServerException("No port available to start the server");
	else {
		// Ajouter le port au tableau des ports OK
		_Config.setPorts(portsOK);
		_Config.setSSLPorts(SSLportsOK);	
	}
}

void HttpServer::initializeSockets(u_int16_t port, bool isSSL, std::vector<u_int16_t> &portsOK) {
	int server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd < 0)
		throw ServerException("Failed to create Socket");

	// Configuration mode non bloquant
	int flags = fcntl(server_fd, F_GETFL, 0);
	if (flags == -1 || fcntl(server_fd, F_SETFL, flags | O_NONBLOCK) == -1)
		throw ServerException("Failed to configure non-blocking mode");
	
	int opt = 1;
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
		throw ServerException("Failed to config the Socket");

	struct sockaddr_in address;
	memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = INADDR_ANY;
	address.sin_port = htons(port);
	portsOK.push_back(port);
	if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
		std::cerr << "Error: " << strerror(errno) << " on port " << port << std::endl;
		close(server_fd);
		portsOK.pop_back();
		return; // ignorer le port s'il n'est pas disponible
	}

	if (listen(server_fd, _Config.getInt("MAX_CONNECTIONS")) < 0)
		throw ServerException("Failed to start listening");

	// Ajouter le socket serveur au epoll
	addToEpoll(server_fd, EPOLLIN);
	_server_fds.push_back(server_fd);

	// 
	if (isSSL) {
		SSL_CTX *ssl_ctx = createSSLContext();
		if (ssl_ctx == NULL)
			throw ServerException("Failed to create SSL context");
		_ssl_contexts[server_fd] = ssl_ctx;;
	}
}

void HttpServer::addToEpoll(int fd, int events) {
	struct epoll_event ev;
	ev.events = events;
	ev.data.fd = fd;

	if (_Config.getString("EPOLL_MODE") == "ET")
		ev.events |= EPOLLET;
	if (epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, fd, &ev) < 0)
		throw ServerException("Failed to add the socket to Epoll");
}

void HttpServer::modifyEpollEvents(int fd, int events) {
	struct epoll_event ev;
	ev.events = events;
	ev.data.fd = fd;

	if (_Config.getString("EPOLL_MODE") == "ET")
		ev.events |= EPOLLET;
	if (epoll_ctl(_epoll_fd, EPOLL_CTL_MOD, fd, &ev) < 0) {
		std::cerr << RED << "Warning: Failed to modify the Epoll events on fd  " << \
			fd << ":" << strerror(errno) << DEFAULT <<std::endl;
		// Gestion selon le type d'erreur rencontree
		switch (errno) {
			case EBADF:
				// le fd n'est plus valide
				removeClient(fd);
				break;
			case ENOENT:
				// le fd n'est pas dans l'epoll
				std::cerr << RED << "Warning: The fd " << fd << " is not in the Epoll" << DEFAULT << std::endl;
				if (epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, fd, &ev) < 0) {
					std::cerr << RED << "Warning: Failed to add the socket to Epoll" << DEFAULT << std::endl;
					removeClient(fd);
				}
				break;
			case EINVAL:
				// le fd n'est pas valide
				std::cerr << RED << "Warning: The fd " << fd << " is not valid" << DEFAULT << std::endl;
				break;
			case EPERM:
				// l'application n'a pas les droits pour modifier les events
				std::cerr << RED << "Warning: The application does not have the rights to modify the events of the Epoll" << DEFAULT << std::endl;
				break;
			default:
				// erreur inconnue
				std::cerr << RED << "Warning: Unknown error" << DEFAULT << std::endl;
				if (errno == ECONNRESET || errno == EPIPE)
					removeClient(fd);
		}
		return;
	}
}

void HttpServer::start() {
	_running = true;
	// Afficher les ports sur lesquels le serveur est démarré
	std::cout << GREEN << "Server is started on the port ";
	for (size_t i = 0; i < _Config.getPorts().size(); ++i) {
		std::cout << _Config.getPorts()[i] << " ";
	}
	std::cout << DEFAULT << std::endl;

	// Afficher les ports SSL sur lesquels le serveur est démarré
	if (_Config.getString("ENABLE_SSL") == "true") {
		std::cout << GREEN << "\tand on the SSL port ";
		for (size_t i = 0; i < _Config.getSSLPorts().size(); ++i) {
			std::cout << _Config.getSSLPorts()[i] << " ";
		}
		std::cout << DEFAULT << std::endl;
	}
	while (_running)
		handleEvents();
}

void HttpServer::handleEvents() {
	struct epoll_event events[_Config.getInt("MAX_EVENTS")];
	while (true) {
		int nfds = epoll_wait(_epoll_fd, events, _Config.getInt("MAX_EVENTS"), _Config.getInt("EPOLL_TIMEOUT"));
		if (nfds < 0) {	
			if (errno == EINTR)
				return;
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
		checkTimeouts(); // Verifie et ferme les connexeions expirees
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
	// Dans les cas SSL, on doit accepter la connexion SSL
	if (_ssl_contexts.find(server_fd) != _ssl_contexts.end()) {
        SSL *ssl = SSL_new(_ssl_contexts[server_fd]);
        SSL_set_fd(ssl, client_fd);
		// Redirection HTTP vers HTTPS si necessaire
        // Lecture du debut de la requete pour diagnostic
		char peek_buffer[256];
		int peek_ret = recv(client_fd, peek_buffer, sizeof(peek_buffer) - 1, MSG_PEEK);
		if (peek_ret > 0)
			peek_buffer[peek_ret] = '\0';
		int ret = SSL_accept(ssl);
		if (ret <= 0) {
			int error = SSL_get_error(ssl, ret);
			unsigned long ssl_err = ERR_get_error();
			char error_string[256];
			ERR_error_string_n(ssl_err, error_string, sizeof(error_string));
			if (error != SSL_ERROR_WANT_READ && error != SSL_ERROR_WANT_WRITE) {
				// Detection d'une redirection HTTP vers HTTPS
				std::string response = "HTTP/1.1 301 Moved Permanently\r\nLocation: https://";
				response.append(extractHost(peek_buffer));
				std::cerr << CYAN << response << DEFAULT << std::endl;
				send(client_fd, response.c_str(), sizeof(response), 0);
				std::cerr << RED << "Connexion HTTP detected in place of HTTPS" << DEFAULT << std::endl;
			} else {
				std::cerr << CYAN << "Debug: SSL_accept" << DEFAULT << std::endl;
				std::cerr << RED << "Error SSL: " << error_string << DEFAULT << std::endl;
			SSL_free(ssl);
			close(client_fd);
			return;
			}
			
		}
		_ssl_connections[client_fd] = ssl;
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

	addToEpoll(client_fd, EPOLLIN);
	_client_data[client_fd] = ClientData();
}

void HttpServer::handleClientRead(int fd) {
	char buffer[_Config.getInt("MAX_REQUEST_SIZE")];
	bool close_connection = false;
	ssize_t bytes = 0;

	if (_ssl_connections.find(fd) != _ssl_connections.end()) {
		SSL *ssl = _ssl_connections[fd];
		for (;;) {
			memset(buffer, 0, _Config.getInt("MAX_REQUEST_SIZE"));
			bytes = safeSSLRead(ssl, buffer, _Config.getInt("MAX_REQUEST_SIZE") - 1);
			if (bytes == -2) {
				std::cerr << "No data, waiting..." << std::endl;
				break; // Pas de données, on attend...
			}
			else if (bytes < 0) {
				std::cerr << RED << " Error safeSSLRead:" << strerror(errno) << DEFAULT << std::endl;
				close_connection = true;
				break;
			} else if (bytes == 0) {
				close_connection = true;
				break;
			}
			
			_client_data[fd].read_buffer.append(buffer, bytes);
		}
	} else {
		for (;;) {
			memset(buffer, 0, _Config.getInt("MAX_REQUEST_SIZE"));
			bytes = safeRecv(fd, buffer, _Config.getInt("MAX_REQUEST_SIZE") - 1);
			if (bytes == -2) {
				std::cerr << "No data, waiting..." << std::endl;
				break; // Pas de données, on attend...
			}
			else if (bytes < 0) {
				std::cerr << RED << " Error safeRecv:" << strerror(errno) << DEFAULT << std::endl;
				close_connection = true;
				break;
			} else if (bytes == 0) {
				close_connection = true;
				break;
			}
			_client_data[fd].read_buffer.append(buffer, bytes);
		}
		_client_data[fd].lastActivity = time(NULL);
	}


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

	if (close_connection) {
		removeClient(fd);
	}
}

void HttpServer::handleClientWrite(int fd) {
	ClientData &client = _client_data[fd];
	const size_t PACKET_SIZE = _Config.getInt("MAX_PACKET_SIZE");

	// Verifie si le client existe encore apres le dernier evenement
	if (_client_data.find(fd) == _client_data.end())
		return;
	try {
		if (_ssl_connections.find(fd) != _ssl_connections.end()) {
			SSL *ssl = _ssl_connections[fd];
			while (!client.write_queue.empty()) {
				std::string &data = client.write_queue.front();
				while (!data.empty()) { // Tant qu'il reste des donnees a envoyer
					size_t to_send = std::min(data.length(), PACKET_SIZE);
					ssize_t bytes = safeSSLWrite(ssl, data.c_str(), to_send);
					if (bytes == -2) {
						std::cerr << "No data, waiting..." << std::endl;
						break; // Pas de données, on attend...
					}
					else if (bytes < 0) {
						std::cerr << RED << " Error safeSSLWrite:" << strerror(errno) << DEFAULT << std::endl;
						removeClient(fd);
						return;
					} else if (bytes == 0) { // La connexion a ete fermee par le client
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
		} else {
			// Limiter la quantite de bytes a envoyer
			while (!client.write_queue.empty()) {
				std::string &data = client.write_queue.front();
				while (!data.empty()) { // Tant qu'il reste des donnees a envoyer
					size_t to_send = std::min(data.length(), PACKET_SIZE);
					ssize_t bytes = safeSend(fd, data.c_str(), to_send);
					if (bytes == -2) {
						std::cerr << "No data, waiting..." << std::endl;
						break; // Pas de données, on attend...
					}
					else if (bytes < 0) {
						std::cerr << RED << " Error safeSend:" << strerror(errno) << DEFAULT << std::endl;
						removeClient(fd);
						return;
					} else if (bytes == 0) { // La connexion a ete fermee par le client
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
	} catch (const std::exception &e) {
		std::cerr << RED << "Error while writing to client: " << e.what() << DEFAULT << std::endl;
		removeClient(fd);
	}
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
	if (_ssl_connections.find(fd) != _ssl_connections.end()) {
		SSL_free(_ssl_connections[fd]);
		_ssl_connections.erase(fd);
	}
	close(fd);
}

SSL_CTX* HttpServer::createSSLContext() {
    SSL_CTX *ctx = SSL_CTX_new(TLS_server_method());
    if (!ctx)
        throw ServerException("Failed to create SSL context");

    if (SSL_CTX_use_certificate_file(ctx, \
		_Config.getString("SSL_CERTIFICATE").c_str(), \
		SSL_FILETYPE_PEM) <= 0 || \
        SSL_CTX_use_PrivateKey_file(ctx, \
		_Config.getString("SSL_CERTIFICATE_KEY").c_str(), \
		SSL_FILETYPE_PEM) <= 0) {
        throw ServerException("Failed to load SSL certificate or key");
	}

	// Set SSL options
	SSL_CTX_set_options(ctx, \
		SSL_OP_NO_SSLv2 | \
		SSL_OP_NO_SSLv3 | \
		SSL_OP_NO_TLSv1 | \
		SSL_OP_NO_TLSv1_1);
    return ctx;
}

void HttpServer::cleanupSSL() {
	for (std::map<int, SSL_CTX*>::iterator it = _ssl_contexts.begin(); it != _ssl_contexts.end(); ++it) {
		SSL_CTX_free(it->second);
	}
	_ssl_contexts.clear();
	for (std::map<int, SSL*>::iterator it = _ssl_connections.begin(); it != _ssl_connections.end(); ++it) {
		SSL_free(it->second);
	}
	_ssl_connections.clear();
}

std::string HttpServer::extractHost(const char *request) {
	std::string peek_buffer(request);
	std::string host_header = "Host: ";
	size_t start = peek_buffer.find(host_header);
	if (start == std::string::npos)
		return "";
	start += host_header.length();
	size_t end = peek_buffer.find("\r\n", start);
	if (end == std::string::npos)
		return "";
	return peek_buffer.substr(start, end - start);
}

void HttpServer::checkTimeouts() {
	time_t now = time(NULL);

	std::map<int, ClientData>::iterator it = _client_data.begin();
	while (it != _client_data.end()) {
		int client_fd = it->first;
		ClientData &data = it->second;

		if ((now - data.creationTime > _Config.getInt("KEEP_ALIVE_TIMEOUT")) || (now - data.lastActivity > _Config.getInt("REQUEST_TIME_OUT"))) {
			removeClient(client_fd);
			it = _client_data.begin();
		} else
			++it;
	}
}

ssize_t	HttpServer::safeRecv(int sockfd, void *buffer, size_t len) {
	ssize_t bytes = recv(sockfd, buffer, len, 0);
	if (bytes > 0)
		return bytes; // Lecture reussie
	if (bytes == 0)
		return 0; // Connexion fermee
	if (errno == EINTR)
		return safeRecv(sockfd, buffer, len); // Interruption, on recommence
	if (errno == EWOULDBLOCK || errno == EAGAIN)
		return -2; // Le Socket est vide
	return -1; // Erreur
}

ssize_t HttpServer::safeSend(int sockfd, const void *buffer, size_t len) {
	ssize_t bytes = send(sockfd, buffer, len, 0);
	if (bytes > 0)
		return bytes; // Ecriture reussie
	if (bytes == 0)
		return 0; // Connexion fermee
	if (errno == EINTR)
		return safeSend(sockfd, buffer, len); // Interruption, on recommence
	if (errno == EWOULDBLOCK || errno == EAGAIN)
		return -2; // Le Socket est plein
	return -1; // Erreur
}

ssize_t HttpServer::safeSSLRead(SSL *ssl, void *buffer, size_t len) {
	ssize_t bytes = SSL_read(ssl, buffer, len);
	if (bytes > 0)
		return bytes; // Lecture reussie
	int ssl_err = SSL_get_error(ssl, bytes);
	if (ssl_err == SSL_ERROR_WANT_READ || ssl_err == SSL_ERROR_WANT_WRITE)
		return -2; // Reessayer plus tard
	if (ssl_err == SSL_ERROR_ZERO_RETURN)
		return 0; // Connexion fermee
	if (ssl_err == SSL_ERROR_SYSCALL)
		return (errno == EINTR) ? safeSSLRead(ssl, buffer, len) : -1; // Erreur
	return -1; // Erreur
}

ssize_t HttpServer::safeSSLWrite(SSL *ssl, const void *buffer, size_t len) {
	ssize_t bytes = SSL_write(ssl, buffer, len);
	if (bytes > 0)
		return bytes; // Ecriture reussie
	int ssl_err = SSL_get_error(ssl, bytes);
	if (ssl_err == SSL_ERROR_WANT_READ || ssl_err == SSL_ERROR_WANT_WRITE)
		return -2; // Reessayer plus tard
	if (ssl_err == SSL_ERROR_ZERO_RETURN)
		return 0; // Connexion fermee
	if (ssl_err == SSL_ERROR_SYSCALL)
		return (errno == EINTR) ? safeSSLWrite(ssl, buffer, len) : -1; // Erreur
	return -1; // Erreur
}