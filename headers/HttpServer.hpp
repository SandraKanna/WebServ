/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpServer.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/19 16:36:00 by pdeson           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "Style.hpp"
#include "HttpRequest.hpp"
#include "ValidateConfig.hpp"
#include "HttpResponse.hpp"
#include "ServerCache.hpp"

class HttpServer
{
public:
	explicit HttpServer(const ValidateConfig &Config);
	~HttpServer();
	ServerCache &getFileCache();
	
	// demarrage du serveur
	void start();
	// arret du serveur
	void stop();

private:
	struct ClientData {
		time_t creationTime;
		time_t lastActivity;
		std::string read_buffer;
		std::queue<std::string> write_queue;
		bool has_pending_writes;
		
		ClientData() : has_pending_writes(false) {
			time(&creationTime);
			time(&lastActivity);
		}
	};

	std::vector<int> _server_fds;
	ValidateConfig _Config;
	int _epoll_fd;
	bool _running;
	ServerCache _fileCache; // Cache des fichiers statiques
	std::map<int, SSL_CTX*> _ssl_contexts; // map des contextes SSL
	std::map<int, SSL*> _ssl_connections; // map des connexions SSL

	std::map<int, ClientData> _client_data;
	
	void initializeSockets();
	void initializeSockets(u_int16_t port, bool isSSL, std::vector<u_int16_t> &portsOK);
	void handleEvents();
	void acceptClient(int server_fd);
	void handleClientRead(int fd);
	void handleClientWrite(int fd);
	void removeClient(int fd);
	void addToEpoll(int fd, int events);
	void modifyEpollEvents(int fd, int events);
	void queueResponse(int fd, const std::string &response);
	void checkTimeouts();
	ssize_t safeRecv(int sockfd, void *buffer, size_t len);
	ssize_t safeSend(int sockfd, const void *buffer, size_t len);
	ssize_t safeSSLRead(SSL *ssl, void *buffer, size_t len);
	ssize_t safeSSLWrite(SSL *ssl, const void *buffer, size_t len);

	// Gérer les connexions SSL
	SSL_CTX *createSSLContext();
	void cleanupSSL();

	// Extraite le Host de la requete client
	std::string extractHost(const char *request);

	// Empecher la copie
	HttpServer(const HttpServer &other);
	HttpServer &operator=(const HttpServer &other);

};