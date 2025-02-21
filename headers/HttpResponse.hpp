/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 16:31:36 by skanna            #+#    #+#             */
/*   Updated: 2025/02/21 12:19:02 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "Style.hpp"
#include "ValidateConfig.hpp"
#include "ServerCache.hpp"


class HttpResponse {
public:
	explicit HttpResponse(const ValidateConfig Config, const MapString& requestParams, const std::string& WebsiteDir, ServerCache &cache, int status);
	~HttpResponse();
	std::string getResponse() const;
	
private:
	ValidateConfig _Config;	
	MapString _requestParams;
	std::string _staticPath;
	int _statusCode;
	std::string _response;

	// Build the response
	void handleRequest();
	std::string createResponse(const std::string &content, const std::string &contentType, const std::string &filename);

	// Methods to handle 3 types of responses
	void handleGET();
	void handlePOST();
	void handleDELETE();
	
	// Cache creation
	ServerCache &_cache;
	
	// helpers
	void handleCGI(const std::string &method);
	std::string tagContentType(const std::string &fullPath);
	std::string getErrorPage(int statusCode) const;
	std::string getStatusMessage(int statusCode) const;
	bool fileExists(const std::string &filePath) const;
	// std::string readFile(const std::string &filePath) const;
	bool isCGI(const std::string &path);

	// CGI helpers
	std::string runCGIScript(const std::string &scriptPath, const std::string &method, bool hasBody, const std::string &requestBody);
	void childProcessCGI(const std::string &scriptPath, const std::string &method, bool hasBody, const std::string &requestBody, int outPipeWrite, int inPipeRead);
	std::string parentProcessCGI(pid_t childPid, int outPipeRead, int inPipeWrite, bool hasBody, const std::string &requestBody);
	
	//cache
	// std::string serveFile(int client_fd, const std::string &filePath);
	
	// Prevent copy and initialization without parameters
	HttpResponse();
	HttpResponse(const HttpResponse & other);
	HttpResponse &operator=(const HttpResponse &other);
	
};


