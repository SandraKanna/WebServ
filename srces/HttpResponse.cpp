/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 20:50:25 by sandra            #+#    #+#             */
/*   Updated: 2025/02/06 01:06:49 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpResponse.hpp"

HttpResponse::HttpResponse(const MapString& requestParams, const std::string &WebsiteDir)
	: _requestParams(requestParams), _staticPath(WebsiteDir), _statusCode(200), _response("") {
		this->buildResponse();
}

void HttpResponse::buildResponse() {
    std::string method = _requestParams.at("Method")[0];
    
    if (method == "GET") {
        handleGET();
    } else if (method == "POST") {
        handlePOST();
    } else if (method == "PUT") {
        handlePUT();
    } else if (method == "DELETE") {
        handleDELETE();
    } else {
        _statusCode = 405;
        std::string content = getErrorPage(405);
        _response = createResponse(content);
    }
}

std::string HttpResponse::getResponse() const {
	return (_response);
}

// ==================== HANDLE REQUEST: GET, POST, DELETE, PUT ==================== //

void HttpResponse::handleGET() {
    std::string path = _requestParams.at("Path")[0];
    std::string fullPath = _staticPath + path;
    std::string content;

    if (fileExists(fullPath)) {
        content = readFile(fullPath);
		_statusCode = 200;
    } else {
		_statusCode = 404;
        content = getErrorPage(404);
    }
	_response = createResponse(content);
}

void HttpResponse::handlePOST() {
    // std::string content = "<html><body><h1>POST request cannot be processed for the moment</h1></body></html>";  
   _statusCode = 401;
	std::string content = getErrorPage(401);
   _response = createResponse(content);
}

void HttpResponse::handlePUT() {
    // std::string content = "<html><body><h1>PUT request cannot be processed</h1></body></html>";
    _statusCode = 418;
	std::string content = getErrorPage(418);
	_response = createResponse(content);
}

void HttpResponse::handleDELETE() {
    // std::string content = "<html><body><h1>DELETE request cannot be processed for the moment</h1></body></html>";
   _statusCode = 401;
   std::string content = getErrorPage(401);
    _response = createResponse(content);
}

// ==================== ERROR RESPONSE HANDLING ==================== //

std::string HttpResponse::getErrorPage(int statusCode) const {
    std::string content;
    switch (statusCode) {
        case 401:
            content = readFile(_staticPath + "/errorPages/error401.html");
            if (content.empty()) {
                content = "<html><body><h1>401 Authentication required</h1></body></html>";
            }
            break;
        case 404:
            content = readFile(_staticPath + "/errorPages/error404.html");
            if (content.empty()) {
                content = "<html><body><h1>404 Not Found</h1></body></html>";
            }
            break;
        case 418:
            content = readFile(_staticPath + "/errorPages/error418.html");
            if (content.empty()) {
                content = "<html><body><h1>418 I'm a Teapot!</h1></body></html>";
            }
            break;
        case 500:
            content = readFile(_staticPath + "/errorPages/error500.html");
            if (content.empty()) {
                content = "<html><body><h1>500 Internal Server Error</h1></body></html>";
            }
            break;
        case 405:
            content = readFile(_staticPath + "/errorPages/error405.html");
            if (content.empty()) {
                content = "<html><body><h1>405 Method Not Allowed</h1></body></html>";
            }
            break;
        default:
            content = "<html><body><h1>Unknown Error</h1></body></html>";
    }
    return (content);
}

// ==================== BUILD THE RESPONSE ==================== //



std::string HttpResponse::createResponse(const std::string& content) {
    char length[32];
    sprintf(length, "%lu", content.length());

    std::string headers = "HTTP/1.1 " + getStatusMessage(_statusCode) + "\r\n";
    headers += "Content-Type: text/html\r\n";
    headers += "Content-Length: ";
    headers += length;
    headers += "\r\nConnection: close\r\n\r\n";

    return (headers + content);
}

// ==================== HELPERS ==================== //

bool HttpResponse::fileExists(const std::string &filePath) const {
    std::ifstream file(filePath.c_str());
    return file.good();
}

std::string HttpResponse::readFile(const std::string &filePath) const {
    std::ifstream file(filePath.c_str());
    std::string content;
    if (file.is_open()) {
        std::stringstream buffer;
        buffer << file.rdbuf();
        content = buffer.str();
        file.close();
    }
    return (content);
}

std::string HttpResponse::getStatusMessage(int statusCode) const {
    switch (statusCode) {
        case 200: return "200 OK";
        case 404: return "404 Not Found";
        case 500: return "500 Internal Server Error";
        case 405: return "405 Method Not Allowed";
        case 401: return "401 Unauthorized";
        case 418: return "418 I'm a Teapot";
        default: return "Unknown Status";
    }
}
