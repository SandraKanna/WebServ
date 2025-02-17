/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/17 17:33:04 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpRequest.hpp"

ClientRequest::ClientRequest(const std::string& rawRequest, const ValidateConfig &Config) : _Config(Config) {
	std::istringstream stream(rawRequest);
	std::string line;

	std::cerr << "Debug in ClientRequest constructor: \n" << rawRequest << std::endl;
	if (std::getline(stream, line)) {
		std::string method, path, version;
		std::istringstream lineStream(line);
		lineStream >> method >> path >> version;

		_requestParams["Method"].push_back(method);
		_requestParams["Path"].push_back(path);
		_requestParams["Version"].push_back(version);
	}

	while (std::getline(stream, line) && line != "\r") {
		trim(line);
		if (line.empty())
			continue;
		
		size_t delimiterPos = line.find(":");
		if (delimiterPos != std::string::npos) {
			std::string key = line.substr(0, delimiterPos);
			std::string value = line.substr(delimiterPos + 1);
			// clean whites
			if (!key.empty() && !value.empty()) {
				trim(key);
				trim(value);
				std::vector<std::string> tokens;
				std::stringstream ss(value);
				std::string token;
				while (std::getline(ss, token, ',')) {
					tokens.push_back(token);
				}
				_requestParams[key] = tokens;
			}
		}
	}
	parseRequest();
}

ClientRequest::~ClientRequest() {
	return;
}

// -------------------------- PARSE ------------------------------ //

void ClientRequest::parseRequest() {
	validateVersion();
	// validatePath();
	validateHeaders();
}

void ClientRequest::validateVersion() const {
	MapString::const_iterator it = _requestParams.find("Version");
	if (it == _requestParams.end() || it->second.empty()) {
		throw std::runtime_error("HTTP version not found in request");
	}

	const	std::string validVersionsArr[] = {"HTTP/1.0", "HTTP/1.1", "HTTP/2.0"};
	std::vector<std::string> validVersions(validVersionsArr, validVersionsArr + sizeof(validVersionsArr) / sizeof(validVersionsArr[0]));


	if (std::find(validVersions.begin(), validVersions.end(), it->second[0]) == validVersions.end()) {
		throw std::runtime_error("Invalid HTTP version: " + it->second[0]);
	}
}

void ClientRequest::validatePath() {
	MapString::iterator it = _requestParams.find("Path");
	
	if (it == _requestParams.end() || it->second.empty()) {
		throw std::runtime_error("Path not found in request");
	}

	const std::string validPathsArr[] = {"/", "/images"};
	std::vector<std::string> validPaths(validPathsArr, validPathsArr + sizeof(validPathsArr) / sizeof(validPathsArr[0]));
	std::string path = it->second[0];
	
	std::cerr << "Debug: Original path from request: " << path << std::endl;
	//redirection ver Home en attendant la page HTML
	std::string docRoot = _Config.getString("DOCUMENT_ROOT");
	std::string fullPath = docRoot + path; 
	if (std::find(validPaths.begin(), validPaths.end(), path) != validPaths.end()) {
		_requestParams["Path"].clear();
		_requestParams["Path"].push_back(fullPath + "index.html");
	} else {
		struct stat buffer;
		if (stat(fullPath.c_str(), &buffer) == 0) {
			if (S_ISDIR(buffer.st_mode)) {
				_requestParams["Path"].clear();
				_requestParams["Path"].push_back(docRoot + "index.html");
				std::cerr << "Debug: Path is a directory, redirected to: " << docRoot + "/index.html" << std::endl;
			} else if (!S_ISREG(buffer.st_mode)) {
				throw std::runtime_error("Invalid path: " + path);
			}
		} else {
			throw std::runtime_error("File not found: " + path);
		}
	}
}

void ClientRequest::validateHeaders() {
	MapString::iterator it = _requestParams.find("User-Agent");
	if (it != _requestParams.end()) {
		const std::string userAgent = it->second[0];
		if (userAgent.find("Mozilla") == std::string::npos && userAgent.find("curl") == std::string::npos) {
			throw std::runtime_error("Unsupported User-Agent: " + userAgent);
		}
	} else {
		throw std::runtime_error("User-Agent header missing");
	}

}

// ---------------------- GETTERS ----------------------------- //
MapString ClientRequest::getRequest() const {
	return (_requestParams);
}


// ---------------------- AUX ----------------------------- //

void ClientRequest::trim(std::string &str) const {
	// handle whites spaces
	size_t start = str.find_first_not_of(" \r\n\t");
	if (start == std::string::npos) {
		str = "";
		return;
	}
	size_t end = str.find_last_not_of(" \r\n\t");
	str = str.substr(start, end - start + 1);
}

std::string ClientRequest::loadErrorPage(const std::string &filePath, const std::string &errorMessage) {
	std::ifstream file(filePath.c_str());
	if (!file.is_open()) {
		return "<html><body><h1>Error</h1><p>" + errorMessage + "</p></body></html>";
	}

	std::stringstream buffer;
	buffer << file.rdbuf();
	return buffer.str();
}
