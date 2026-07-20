/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/03/03 12:02:05 by skanna           ###   ########.fr       */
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
		body = body.substr(0, body.length() - 1); // fixed: assign substr result to actually trim the trailing newline (was a no-op)
		_requestParams["Body"].push_back(body);
	}

	parseRequest();
}

ClientRequest::~ClientRequest() {
	return;
}

// ==================== GETTERS ===================== //
MapString ClientRequest::getRequest() const {
	return (_requestParams);
}

int ClientRequest::getStatus() const {
	return (_status);
}

// ==================== PARSE ====================== //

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

// fix: decode percent-encoding (e.g. "%20" = space) before filesystem calls.
// The browser escapes special characters for the URL, but the file on disk
// has the literal character — without this, filenames with spaces or accents
// returned 404 and broke the UI (e.g. when deleting an uploaded file).
static std::string urlDecode(const std::string &s) {
	std::string result;
	for (size_t i = 0; i < s.size(); ++i) {
		if (s[i] == '%' && i + 2 < s.size()
			&& std::isxdigit(static_cast<unsigned char>(s[i+1]))
			&& std::isxdigit(static_cast<unsigned char>(s[i+2]))) {
			std::string hex = s.substr(i + 1, 2);
			char decoded = static_cast<char>(std::strtol(hex.c_str(), NULL, 16));
			result.push_back(decoded);
			i += 2;
		} else if (s[i] == '+') {
			result.push_back(' ');
		} else {
			result.push_back(s[i]);
		}
	}
	return result;
}

void ClientRequest::validatePath() {
	std::string docRoot = _Config.getString("DOCUMENT_ROOT");
	MapString::iterator it = _requestParams.find("Path");
	if (it == _requestParams.end() || it->second.empty()) {
		_status = 404;
		std::cerr << RED "Error: no path in the request" << DEFAULT << std::endl;
		return;
	}
	std::string original = urlDecode(it->second[0]); // fixed: decode scapes before use
	std::string normalized = normalizePath(original);
	
	struct stat buffer;
	std::string fullPath = docRoot + normalized;
	// verify if it's a valid path
	if (!fileExists(fullPath)) {
		_status = 404;
		std::cerr << RED "Error: not a valid path after normalization: " << fullPath << DEFAULT << std::endl;
		return;
	}
	// process directories
	if (stat(fullPath.c_str(), &buffer) == 0) {
		if (S_ISDIR(buffer.st_mode)) {
			_status = 405;
			std::cerr << RED "Unauthorized: folders are not accessible by the client!" << DEFAULT << std::endl;
			return;
		}
	}

	// process protected paths
	if (normalized == "/upload.html")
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
		} 
	}
	// redirect to normalized path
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
	if (S_ISREG(buffer.st_mode)) {
		_requestParams["Path"].clear();
		_requestParams["Path"].push_back(fullPath);
	}
}

// ==================== HELPERS ===================== //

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
