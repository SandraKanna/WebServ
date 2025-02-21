/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/21 11:25:54 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpRequest.hpp"

ClientRequest::ClientRequest(const std::string& rawRequest, const ValidateConfig &Config) : _Config(Config) {
	std::istringstream stream(rawRequest);
	std::string line;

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
	std::string body;
	while (std::getline(stream, line)) {
		body += line + "\n";
	}
	if (!body.empty()) {
		body.substr(0, body.length() - 1); // Supprime le dernier '\n'
		_requestParams["Body"].push_back(body);
	}
	parseRequest();
}

ClientRequest::~ClientRequest() {
	return;
}

// ---------------------- GETTERS ----------------------------- //
MapString ClientRequest::getRequest() const {
	return (_requestParams);
}

// -------------------------- PARSE ------------------------------ //

void ClientRequest::parseRequest() {
	validateVersion();
	validatePath();
	validateAgent();
}

void ClientRequest::validateVersion() {
	MapString::const_iterator it = _requestParams.find("Version");
	if (it == _requestParams.end() || it->second.empty()) {
		sendTeaPot();
		return;
	}

	const	std::string validVersionsArr[] = {"HTTP/1.0", "HTTP/1.1", "HTTP/2.0"};
	std::vector<std::string> validVersions(validVersionsArr, validVersionsArr + sizeof(validVersionsArr) / sizeof(validVersionsArr[0]));

	if (std::find(validVersions.begin(), validVersions.end(), it->second[0]) == validVersions.end()) {
		sendTeaPot();
	}
}

void ClientRequest::validatePath() {
	MapString::iterator it = _requestParams.find("Path");
	
	if (it == _requestParams.end() || it->second.empty()) {
		_requestParams["Path"].push_back(_Config.getString("ERROR_PAGES_404"));
		return;
	}
	
	std::string path = normalizePath(it->second[0]);
	std::cerr << RED "DEbug: in validatepath path: " << path << DEFAULT << std::endl;
	struct stat buffer;
	std::string docRoot = _Config.getString("DOCUMENT_ROOT");
	std::string fullPath = docRoot + path; 
	if (stat(fullPath.c_str(), &buffer) == 0) {
		std::cerr << RED "Debug: path exists" DEFAULT << std::endl;
		if (S_ISDIR(buffer.st_mode)) {
			std::cerr << RED "Debug: path is a directory" DEFAULT << std::endl;
			// c'est un repertoire
			if (path == "/" || path == "/media/" || path == "/media") {
				std::cerr << RED "Debug: redirection to home" DEFAULT << std::endl;
				_requestParams["Path"].clear();
				_requestParams["Path"].push_back(docRoot + "/index.html");
			}
			else {
				// DIR *dir;
				// dir = opendir(fullPath.c_str());
				// if (!dir) {
				// 	std::cerr << RED "Debug: not a directory" DEFAULT << std::endl;
					sendTeaPot();
				// 	return;
				// }
				// std::cerr << RED "Debug: path is a directory and could be opened" DEFAULT << std::endl;

			}
		} else if (S_ISREG(buffer.st_mode)) {
			// c'est un fichier
			std::cerr << RED "Debug: path is a file" DEFAULT << std::endl;
			if (fileExists(fullPath)) {
				// std::cerr << "Debug: Original path from request: " << path << std::endl;
				_requestParams["Path"].clear();
				_requestParams["Path"].push_back(fullPath);
			}
		}
	}
}

void ClientRequest::validateAgent() {
	MapString::iterator it = _requestParams.find("User-Agent");
	if (it != _requestParams.end()) {
		const std::string userAgent = it->second[0];
		if (userAgent.find("Mozilla") == std::string::npos && userAgent.find("curl") == std::string::npos) {
			sendTeaPot();
		}
	} else {
		sendTeaPot();
	}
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

std::string ClientRequest::normalizePath(const std::string &path) {
	std::string result = path;
	//trim extra slashes at the begining
	while (result.find("//") != std::string::npos) {
		size_t pos = result.find("//");
		result.erase(pos, 1);
	}
	//trim extra slashes at the end
	while (result.size() > 1 && result[result.size()-1] == '/') {
        result.erase(result.size()-1, 1);
    }
	_requestParams["Path"].clear();
	_requestParams["Path"].push_back(result);
	return (result);
}

void ClientRequest::sendTeaPot() {
	_requestParams["Method"].clear();
	_requestParams["Method"].push_back("GET");
	_requestParams["Path"].clear();
	_requestParams["Path"].push_back(_Config.getString("DOCUMENT_ROOT")+_Config.getString("ERROR_PAGES_418_1"));
	std::cerr << RED "Debug: sending teapot" DEFAULT << std::endl;

}

bool ClientRequest::fileExists(const std::string &filePath) const {
	std::ifstream file(filePath.c_str());
	return (file.good());
}
