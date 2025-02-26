/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/25 18:52:59 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpRequest.hpp"

ClientRequest::ClientRequest(const std::string& rawRequest, const ValidateConfig &Config) : _Config(Config), _status(200) {
	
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

	// std::clog << YELLOW << "\n============== Debug: RAW REQUEST ====================" << std::endl;
	// MapString request = _requestParams;
	// for (MapString::iterator it = request.begin(); it != request.end(); ++it) {
	// 	std::clog << "Key: " << it->first << " -> ";
	// 	for (size_t i = 0; i < it->second.size(); ++i)
	// 		std::clog << it->second[i] << " ";
	// 	std::clog << std::endl;
	// }
	// std::clog << DEFAULT << std::endl;
		
	parseRequest();
}

ClientRequest::~ClientRequest() {
	return;
}

// ---------------------- GETTERS ----------------------------- //
MapString ClientRequest::getRequest() const {
	return (_requestParams);
}

int ClientRequest::getStatus() const {
	return (_status);
}

// -------------------------- PARSE ------------------------------ //

void ClientRequest::parseRequest() {
	validateAgent();
	if (_status == 200)
		validateVersion();
	if (_status == 200)
		validatePath();
}

void ClientRequest::validateAgent() {
	MapString::iterator it = _requestParams.find("User-Agent");
	if (it != _requestParams.end()) {
		const std::string userAgent = it->second[0];
		if (userAgent.find("Mozilla") == std::string::npos && \
			userAgent.find("curl") == std::string::npos) {
			_status = 418;
			std::clog << YELLOW "User-Agent not supported! Take some tea and try again!" << DEFAULT << std::endl;
		}
	} else {
		_status = 418;
		std::clog << YELLOW "User-Agent not found! Take some tea and try again!" << DEFAULT << std::endl;
	}
}

void ClientRequest::validateVersion() {
	MapString::const_iterator it = _requestParams.find("Version");
	if (it == _requestParams.end() || it->second.empty()) {
		_status = 418;
		std::clog << YELLOW "HTTP version not specified! Take some tea!" << DEFAULT << std::endl;
		return;
	}
	
	const	std::string validVersionsArr[] = {"HTTP/1.0", "HTTP/1.1", "HTTP/2.0"};
	std::vector<std::string> validVersions(validVersionsArr, validVersionsArr + sizeof(validVersionsArr) / sizeof(validVersionsArr[0]));
	
	if (std::find(validVersions.begin(), validVersions.end(), it->second[0]) == validVersions.end()) {
		_status = 418;
		std::clog << YELLOW "HTTP version not supported! Take some tea!" << DEFAULT << std::endl;
	}
}

void ClientRequest::validatePath() {
	std::string docRoot = _Config.getString("DOCUMENT_ROOT");
	MapString::iterator it = _requestParams.find("Path");
	if (it == _requestParams.end() || it->second.empty()) {
		_status = 404;
		std::cerr << RED "Error: no path in the request" << DEFAULT << std::endl;
		return;
	}
	std::string original = it->second[0];
	std::string normalized = normalizePath(original);

	struct stat buffer;
	std::string fullPath = docRoot + normalized;

	// process directories
	if (stat(fullPath.c_str(), &buffer) == 0) {
		std::cerr << BLUE "path exists" << DEFAULT << std::endl;
		if (S_ISDIR(buffer.st_mode)) {
			// c'est un repertoire
			if (normalized == "/medias" && _Config.isBool("ENABLE_DIRECTORY_LISTING")) {
				_status = 200;
			// 	std::cerr << YELLOW "granting acces to /medias" << DEFAULT << std::endl;
			// 	return ;
			}
			if (normalized == "/medias" && !_Config.isBool("ENABLE_DIRECTORY_LISTING")) {
				_status = 418;
				std::cerr << YELLOW "TeaPot: Listing not Enabled" << DEFAULT << std::endl;
				return ;
			}
			else {
				_status = 405;
				std::cerr << YELLOW "Warning: The only directory accessible is /medias/ " << DEFAULT << std::endl;
				return;
			}
		}
	}
	
	if ((normalized == "/upload.html" && fileExists(fullPath)) ||  normalized == "/medias")
	{
		MapString::iterator cookieIt = _requestParams.find("Cookie");
		if (cookieIt == _requestParams.end() || cookieIt->second.empty() ||
			cookieIt->second[0].find("PHPSESSID") == std::string::npos) {
			_status = 301;
			_requestParams["Path"].clear();
			_requestParams["Path"].push_back(docRoot + "/login.html");
			_requestParams["Location"].clear();
			_requestParams["Location"].push_back("/login.html");
			std::clog << YELLOW "Redirecting to login page due to missing session cookie" << DEFAULT << std::endl;
			return;
		} else {
			_requestParams["Path"].clear();
			_requestParams["Path"].push_back(fullPath);
			return;
		}
	}
	if (normalized != original) {
		_status = 301;
		_requestParams["Path"].clear();
		_requestParams["Path"].push_back(docRoot + normalized);
		_requestParams["Location"].clear();
		_requestParams["Location"].push_back(normalized);
		
		std::clog << YELLOW "301: Updated Location: " << _requestParams["Location"][0] << DEFAULT << std::endl;
		std::clog << YELLOW "301: Updated path: " << _requestParams["Path"][0] << DEFAULT << std::endl;
		return;
	}

	// process regular files
	if (stat(fullPath.c_str(), &buffer) == 0 && S_ISREG(buffer.st_mode)) {
        if (fileExists(fullPath)) {
            _requestParams["Path"].clear();
            _requestParams["Path"].push_back(fullPath);
        } else {
            _status = 404;
            std::cerr << RED "Error: parsed file " << fullPath << " doesn't exist" << DEFAULT << std::endl;
        }
    }
	
	// if (stat(fullPath.c_str(), &buffer) == 0) {
	// 	if (S_ISREG(buffer.st_mode)) {
	// 		// c'est un fichier
	// 		if (original.find("upload.html") != std::string::npos && fileExists(fullPath)) {
	// 			// Verifier la presence du cookie de session
	// 			MapString::iterator cookieIt = _requestParams.find("Cookie");
	// 			if (cookieIt == _requestParams.end() || cookieIt->second.empty() || cookieIt->second[0].find("PHPSESSID") == std::string::npos) {
	// 				_status = 301;
	// 				_requestParams["Path"].clear();
	// 				_requestParams["Path"].push_back(docRoot + "/login.html");
	// 				return;
	// 			} else {
	// 				_requestParams["Path"].clear();
	// 				_requestParams["Path"].push_back("/upload.html");
	// 			}
	// 		}
	// 		else if (fileExists(fullPath)) {
	// 			_requestParams["Path"].clear();
	// 			_requestParams["Path"].push_back(fullPath);
	// 		}
	// 		else {
	// 			_status = 404;
	// 			std::cerr << RED "Error: parsed file " << fullPath << " doesn't exist" << DEFAULT << std::endl;
	// 		}
	// 	}
	// }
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
	std::string result;
	for (std::size_t i = 0; i < path.size(); ++i) {
		// Stop at the first double slash
		if (i > 0 && path[i] == '/' && path[i-1] == '/') {
			break;
		}
		// only accept alphanumeric characters after a slash (file/folder name expected)
		if (path[i] == '/' && (i + 1 < path.size()) && \
			!std::isalnum(static_cast<unsigned char>(path[i+1]))) {
			break;
		}
		result.push_back(path[i]);
	}
	// trim lasrt "/" if not root
	if (result.size() > 1 && result[result.size()-1] == '/') {
		result.erase(result.size()-1, 1);
	}
	// redirect to HOME if empty
	if (result.empty() || result == "/") {
		result = "/index.html";
	}
	return result;
}

bool ClientRequest::fileExists(const std::string &filePath) const {
	std::ifstream file(filePath.c_str(), std::ios::binary); // always open in binary mode
	return (file.good());
}
