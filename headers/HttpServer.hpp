/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpServer.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/06 01:00:06 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "Style.hpp"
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
	std::string createHttpResponse(const std::string &content);

	// Empecher la copie
	HttpServer(const HttpServer &other);
	HttpServer &operator=(const HttpServer &other);

};