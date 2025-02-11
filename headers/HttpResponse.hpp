/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 16:31:36 by skanna            #+#    #+#             */
/*   Updated: 2025/02/07 16:39:59 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "Style.hpp"
#include "ValidateConfig.hpp"

class HttpResponse {
public:
	explicit HttpResponse(const ValidateConfig Config, const MapString& requestParams, const std::string& WebsiteDir);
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
	std::string createResponse(const std::string& content, const std::string& contentType);

	// Methods to handle 4 types of responses
	void handleGET();
	void handlePOST();
	void handlePUT();
	void handleDELETE();
   
	// helpers
	std::string tagContentType(const std::string &fullPath);
	std::string getErrorPage(int statusCode) const;
	std::string getStatusMessage(int statusCode) const;
	bool fileExists(const std::string &filePath) const;
	std::string readFile(const std::string &filePath) const;

	// Prevent copy and initialization without parameters
	HttpResponse();
	HttpResponse(const HttpResponse & other);
	HttpResponse &operator=(const HttpResponse &other);
	
};


