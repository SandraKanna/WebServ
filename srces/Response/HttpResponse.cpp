/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: Invalid date        by                   #+#    #+#             */
/*   Updated: 2025/03/03 12:53:15 by pdeson           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#include "HttpResponse.hpp"

HttpResponse::HttpResponse(const ValidateConfig Config, const MapString& requestParams, ServerCache &cache, int status)
	: _Config(Config)
	, _requestParams(requestParams)
	, _statusCode(status)
	, _response("")
	, _cache(cache) {
	
	_staticPath = _Config.getString("DOCUMENT_ROOT");
	this->handleRequest();
}

HttpResponse::~HttpResponse() {}

// ==================== GETTER ==================== //

std::string HttpResponse::getResponse() const {
	return (_response);
}

// ==================== PARSE AND BUILD THE RESPONSE ==================== //

void HttpResponse::handleRequest() {
	std::string method = _requestParams.at("Method")[0];
	if (method == "GET") {
		handleGET();
	} else if (method == "POST") {
		handlePOST();
	} else if (method == "DELETE") {
		handleDELETE();
	} else {
		_statusCode = 405;
		std::string content = getErrorPage(_statusCode);
		_response = createResponse(content, "text/html", "");
	}
}

// ==================== HANDLE REQUEST: GET, POST, DELETE ==================== //

void HttpResponse::handleGET() {
	std::string error;
	if (_statusCode != 200 && _statusCode != 301) {
		error = getErrorPage(_statusCode);
		_response = createResponse(error, "text/html", "");
		return;
	}
	
	std::string path = _requestParams.at("Path")[0];
	
	// process scripts
	if (isCGI(path)) {
		handleCGI("GET");
		return;
	}
	
	std::string fileContent = "";
	if (fileExists(path)) {
		fileContent = _cache.readFile(path);
	}
	
	// process Upload page and Directory listing
	if (path.find("upload.html") != std::string::npos && !fileContent.empty()) {
		if (!_Config.isBool("ENABLE_DIRECTORY_LISTING")) {
			_statusCode = 403;
			std::clog << RED "Forbidden. Directory listing not enabled." << DEFAULT << std::endl;
			error = getErrorPage(_statusCode);
			_response = createResponse(error, "text/html", "");
		} else {
			std::clog << YELLOW "Generating media list from: " << _staticPath + "/medias/" << DEFAULT << std::endl;
			std::string mediaList = generateListPage(_staticPath + "/medias");
			std::string combinedContent = fileContent + "\n" + mediaList;
			_response = createResponse(combinedContent, "text/html", "");
		}
		return;
	}
	
	// Process regular files
	if (!fileContent.empty()) {
		std::string contentType = tagContentType(path);
		std::string filename = path.substr(path.find_last_of('/') + 1);
		bool isImage = (contentType.find("image/") != std::string::npos);
		std::string finalFilename = isImage ? filename : "";
		_response = createResponse(fileContent, contentType, finalFilename);
	} else {
		_statusCode = 404;
		error = getErrorPage(_statusCode);
		_response = createResponse(error, "text/html", "");
	}
}

void HttpResponse::handlePOST() {
	// Gestion de Expect: 100-continue
	// if (_requestParams.find("Expect") != _requestParams.end() && _requestParams["Expect"][0] == "100-continue") {
	// 	std::cout << "HTTP/1.1 100 Continue\r\n\r\n" << std::flush; 
	// 	return;
	// }
	std::string path = _requestParams.at("Path")[0];
	if (isCGI(path)) {
		handleCGI("POST");
		return;
	}
	_statusCode = 405;
	std::string content = getErrorPage(_statusCode);	
	_response = createResponse(content, "text/html", "");
}

void HttpResponse::handleDELETE() {
	std::string path = _requestParams.at("Path")[0];
	std::string content;
	std::clog << BLUE "DELETE path: " << path << DEFAULT << std::endl;
	if (path.find("medias") == std::string::npos) {
		std::clog << RED "is not /medias folder: " << path << DEFAULT << std::endl;
		_statusCode = 403;
		content = getErrorPage(_statusCode);
		_response = createResponse(content, "text/html", "");
		return;
	}

	if (fileExists(path)) {
		if (std::remove(path.c_str()) == 0) {
			_statusCode = 200;
			content = "{\"message\": \"File deleted successfully.\"}";
			_response = createResponse(content, "application/json", "");
		} else {
			_statusCode = 500;
			content = getErrorPage(_statusCode);
			_response = createResponse(content, "text/html", "");
		}
	} else {
		_statusCode = 404;
		content = getErrorPage(_statusCode);
		_response = createResponse(content, "text/html", "");
	}
}

// ==================== ERROR RESPONSE HANDLING ==================== //

std::string HttpResponse::getErrorPage(int statusCode) const {
	std::string content;
	switch (statusCode) {
		case 401:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_401"));
			if (content.empty()) {
				content = "<html><body><h1>401 Authentication required</h1></body></html>";
			}
			break;
		case 403:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_403"));
			if (content.empty()) {
				content = "<html><body><h1>403 Forbidden access</h1></body></html>";
			}
			break;
		case 404:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_404"));
			if (content.empty()) {
				content = "<html><body><h1>404 Not Found</h1></body></html>";
			}
			break;
		case 405:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_405"));			
			if (content.empty()) {
				content = "<html><body><h1>405 Method Not Allowed</h1></body></html>";
			}
			break;
		case 418:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_418"));
			if (content.empty()) {
				content = "<html><body><h1>418 I'm a Teapot!</h1></body></html>";
			}
			break;
		case 500:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_500"));
			if (content.empty()) {
				content = "<html><body><h1>500 Internal Server Error</h1></body></html>";
			}
			break;
		default:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_418"));
			if (content.empty()) {
				std::cerr << RED "Unkwon HTTP error" << DEFAULT << std::endl;
				content = "<html><body><h1>418 Would you like a cup of tea?</h1></body></html>";
			}
	}
	return (content);
}

// ==================== HELPERS ==================== //

std::string HttpResponse::tagContentType(const std::string &fullPath) {
	// Tag Content-Type based on extension name for static content
	std::string extension = fullPath.substr(fullPath.find_last_of('.') + 1);
	std::string contentType;
	
	if (extension == "html" || extension == "htm") {
		contentType = "text/html";
	} else if (extension == "css") {
		contentType = "text/css";
	} else if (extension == "js") {
		contentType = "application/javascript";
	} else if (extension == "jpg" || extension == "jpeg") {
		contentType = "image/jpeg";
	} else if (extension == "png") {
		contentType = "image/png";
	} else if (extension == "gif") {
		contentType = "image/gif";
	} else if (extension == "bmp") {
		contentType = "image/bmp";
	} else if (extension == "ico") {
		contentType = "image/x-icon";
	} else if (extension == "pdf") {
		contentType = "application/pdf";
	} else {
		contentType = "application/octet-stream";  // Default for binary files
	}
	return (contentType);
}

bool HttpResponse::fileExists(const std::string &filePath) const {
	std::ifstream file(filePath.c_str(), std::ios::binary); //always open in binary mode
	return (file.good());
}

std::string HttpResponse::getStatusMessage(int statusCode) const {
	switch (statusCode) {
		case 301: return "301 Moved permanently";
		case 401: return "401 Unauthorized";
		case 403: return "403 Forbidden";
		case 404: return "404 Not Found";
		case 405: return "405 Method Not Allowed";
		case 418: return "418 I'm a Teapot";
		case 500: return "500 Internal Server Error";
		default: return "200 OK";
	}
}

bool HttpResponse::isCGI(const std::string &path) {
	std::string cgi = _Config.getString("CGI_BIN");
	if (path.find(cgi) != std::string::npos) {
		return (true);
	}
	return (false);
}


void HttpResponse::trim(std::string &str) const {
	// handle whites spaces
	size_t start = str.find_first_not_of(" \r\n\t");
	if (start == std::string::npos) {
		str = "";
		return;
	}
	size_t end = str.find_last_not_of(" \r\n\t");
	str = str.substr(start, end - start + 1);
}