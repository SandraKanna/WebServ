/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpServer.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/06 19:49:52 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "Style.hpp"
#include "../headers/HttpRequest.hpp"
#include "ValidateConfig.hpp"
#include "HttpResponse.hpp"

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

	// Empecher la copie
	HttpServer(const HttpServer &other);
	HttpServer &operator=(const HttpServer &other);

};