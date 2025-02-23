/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/23 02:16:57 by sandra           ###   ########.fr       */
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
	validateVersion();
	validatePath();
	validateAgent();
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
	std::clog << YELLOW "original path requested: " << original << DEFAULT << std::endl;
	std::string normalized = normalizePath(original);
	std::clog << YELLOW "normalized path: " << normalized << DEFAULT << std::endl;
	if (normalized != original) {
		_requestParams["Path"].clear();
		if (normalized == "/") {
			_status = 301;
			_requestParams["Path"].push_back("/index.html");
			std::clog << YELLOW "Redirection to: " << _requestParams["Path"][0] << DEFAULT << std::endl;
		}
		
		return;
	}	
	
	struct stat buffer;
	std::string fullPath = docRoot + normalized; 
	if (stat(fullPath.c_str(), &buffer) == 0) {
		if (S_ISDIR(buffer.st_mode)) {
			// c'est un repertoire
			if (normalized != "/medias/" && normalized != "/medias") {
				_status = 405;
				std::cerr << YELLOW "Warning: The only directory accessible is /medias/ " << DEFAULT << std::endl;
			}
		}
		else if (S_ISREG(buffer.st_mode)) {
			// c'est un fichier
			if (fileExists(fullPath)) {
				_requestParams["Path"].clear();
				_requestParams["Path"].push_back(fullPath);
			}
			else {
				_status = 404;
				std::cerr << RED "Error: parsed file " << fullPath << " doesn't exist" << DEFAULT << std::endl;
			}
		}
	}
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
    bool lastWasSlash = false;

    // Eliminar barras dobles "//" del path
    for (size_t i = 0; i < path.size(); ++i) {
        char c = path[i];
        if (c == '/') {
            if (!lastWasSlash) {
                result += c; // Añade un solo slash
                lastWasSlash = true;
            }
        } else {
            result += c;
            lastWasSlash = false;
        }
    }

    // Eliminar barra final si no es raíz "/"
    if (result.size() > 1 && result[result.size() - 1] == '/') {
        result.erase(result.size() - 1);
    }

    // Si la ruta queda vacía, establece "/"
    if (result.empty()) {
        result = "/";
    }

    std::clog << YELLOW "Normalized path: " << result << DEFAULT << std::endl;
    return result;
}

bool ClientRequest::fileExists(const std::string &filePath) const {
	std::ifstream file(filePath.c_str(), std::ios::binary); // always open in binary mode
	return (file.good());
}
