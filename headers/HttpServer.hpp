/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpServer.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/03 16:44:53 by pdeson           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include <iostream>
#include <fstream>
#include <stdexcept>
#include <cstring>
#include <vector>
#include <stdio.h>
#include <map>
#include <queue>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <netinet/in.h>
#include <cerrno>

class HttpServer
{
public:
	explicit HttpServer(const std::vector<u_int16_t> &ports);
	~HttpServer();
	
	// demarrage du serveur
	void start();

private:
	struct ClientData {
		std::string read_buffer;
		std::queue<std::string> write_queue;
		bool has_pending_writes;

		ClientData() : has_pending_writes(false) {}
	};

	std::vector<int> _server_fds;
	std::vector<u_int16_t> _ports;
	int _epoll_fd;
	bool _running;

	std::map<int, ClientData> _client_data;
	static const int MAX_EVENTS = 10;
	static const int BUFFER_SIZE = 1024;
	
	void initializeSockets();
	void handleEvents();
	void acceptClient(int server_fd);
	void handleClientRead(int fd);
	void handleClientWrite(int fd);
	void removeClient(int fd);
	void addToEpoll(int fd, int events);
	void modifyEpollEvents(int fd, int events);
	void queueResponse(int fd, const std::string &response);
	std::string createHttpResponse(const std::string &content);

	// Empecher la copie
	HttpServer(const HttpServer &other);
	HttpServer &operator=(const HttpServer &other);

};