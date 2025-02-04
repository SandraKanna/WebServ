/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpServer.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/04 23:06:09 by sandra           ###   ########.fr       */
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
#include "ValidateConfig.hpp"


class HttpServer
{
public:
	explicit HttpServer(const ValidateConfig &Config);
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
	ValidateConfig _Config;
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