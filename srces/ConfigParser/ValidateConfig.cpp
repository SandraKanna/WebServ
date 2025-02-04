/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ValidateConfig.cpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/04 21:12:36 by sandra            #+#    #+#             */
/*   Updated: 2025/02/04 23:16:33 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ValidateConfig.hpp"

ValidateConfig::ValidateConfig(const std::map<std::string, std::vector<std::string> >& rawConfig)
	: _rawConfig(rawConfig)
{
	_configOk = _rawConfig;
}

ValidateConfig::~ValidateConfig() {}

// Check the required config data to initialize the server
void ValidateConfig::validate() {
	// --- Required: PORTS ---
	std::map<std::string, std::vector<std::string> >::iterator it = _configOk.find("PORTS");
	if (it == _configOk.end() || it->second.empty()) {
		throw std::runtime_error("The key PORTS should exist and have at least one value.");
	}
		// expand ranges, validate data and store in a vector<int>
	std::vector<int> portList;
	std::vector<std::string> expandedPorts;
	for (size_t i = 0; i < it->second.size(); ++i) {
		const std::string& token = it->second[i];
		// handle ranges
		if (token.find(':') != std::string::npos) {
			std::vector<int> rangePorts = parsePortRange(token);
			for (size_t j = 0; j < rangePorts.size(); ++j) {
				// validate uint16
				if (rangePorts[j] < 0 || rangePorts[j] > 65535) {
					throw std::runtime_error("Port value out of range: " + token);
				}
				portList.push_back(rangePorts[j]);
				std::ostringstream oss;
				oss << rangePorts[j];
				expandedPorts.push_back(oss.str());
			}
		} else {
			// handle single
			char* endptr;
			long port = std::strtol(token.c_str(), &endptr, 10);
			if (*endptr != '\0') {
				throw std::runtime_error("Invalid port format in PORTS: " + token);
			}
			if (port < 0 || port > 65535) {
				throw std::runtime_error("Port value out of range: " + token);
			}
			portList.push_back(static_cast<int>(port));
			expandedPorts.push_back(token);
		}
	}
	_configOk["PORTS"] = expandedPorts; //store strings
	_configOkInt["PORTS"] = portList; //store ints

	// --- Required: DOCUMENT_ROOT ---
	it = _configOk.find("DOCUMENT_ROOT");
	if (it == _configOk.end() || it->second.empty() || !isValidPath(it->second[0])) {
		throw std::runtime_error("DOCUMENT_ROOT is not defined or the path does not exist.");
	}
	
	// --- Required: MAX_CONNECTIONS ---
	it = _configOk.find("MAX_CONNECTIONS");
	if (it == _configOk.end() || it->second.empty()) {
		// Assign default value if not defined
		_configOk["MAX_CONNECTIONS"].push_back("1024");
		it = _configOk.find("MAX_CONNECTIONS");
	}
	{
		char* endptr;
		long maxCon = std::strtol(it->second[0].c_str(), &endptr, 10);
		if (*endptr != '\0' || maxCon < 1) {
			throw std::runtime_error("MAX_CONNECTIONS should be an integer greater than 0.");
		}
		if (maxCon > FD_SETSIZE) {
			std::ostringstream oss;
			oss << FD_SETSIZE;
			throw std::runtime_error("MAX_CONNECTIONS should be smaller than FD_SETSIZE (" + oss.str() + ").");
		}
	}
	
	// --- Required: IP ---
	it = _configOk.find("IP_ADDRESS");
	if (it->second.empty() || !isValidIpAddress(it->second[0])) {
		throw std::runtime_error("Invalid format for IP_ADDRESS");
	}	
}

// ----------------- GETTERS -------------------- //

int ValidateConfig::getInt(const std::string &key) const {
	std::map<std::string, std::vector<std::string> >::const_iterator it = _configOk.find(key);
	if (it == _configOk.end() || it->second.empty()) {
		throw std::runtime_error("Key not found: " + key);
	}
	char* endptr;
	long value = std::strtol(it->second[0].c_str(), &endptr, 10);
	if (*endptr != '\0') {
		throw std::runtime_error("Value for key " + key + " is not a valid integer.");
	}
	return static_cast<int>(value);
}

std::string ValidateConfig::getString(const std::string &key) const {
	std::map<std::string, std::vector<std::string> >::const_iterator it = _configOk.find(key);
	if (it == _configOk.end() || it->second.empty()) {
		throw std::runtime_error("Key not found: " + key);
	}
	return it->second[0];
}

std::vector<int> ValidateConfig::getIntList(const std::string &key) const {
	std::map<std::string, std::vector<int> >::const_iterator it = _configOkInt.find(key);
	if (it == _configOkInt.end()) {
		throw std::runtime_error("Key not found in numeric config: " + key);
	}
	return it->second;
}

std::vector<std::string> ValidateConfig::getStringList(const std::string &key) const {
	std::map<std::string, std::vector<std::string> >::const_iterator it = _configOk.find(key);
	if (it == _configOk.end()) {
		throw std::runtime_error("Key not found: " + key);
	}
	return it->second;
}

const std::map<std::string, std::vector<std::string> >& ValidateConfig::getConfig() const {
    return _configOk;
}


// --------------  auxiliar ---------------- //

bool ValidateConfig::isValidPath(const std::string &path) const {
	struct stat buffer;
	return (stat(path.c_str(), &buffer) == 0);
}

// validate classic format "xxx.xxx.xxx.xxx"
bool ValidateConfig::isValidIpAddress(const std::string &ip) const {
	std::string segments[4];
	size_t pos = 0;
	int segmentCount = 0;
	size_t startPos = 0;
	while ((pos = ip.find('.', startPos)) != std::string::npos && segmentCount < 4) {
		segments[segmentCount++] = ip.substr(startPos, pos - startPos);
		startPos = pos + 1;
	}
	if (segmentCount != 3) return false;
	segments[3] = ip.substr(startPos);
	for (int i = 0; i < 4; ++i) {
		int num = std::atoi(segments[i].c_str());
		if (num < 0 || num > 255) {
			return false;
		}
	}
	return true;
}

std::vector<std::string> ValidateConfig::parseRange(const std::string &value) const {
	std::vector<std::string> result;
	size_t colonPos = value.find(':');
	if (colonPos == std::string::npos) {
		result.push_back(value);
		return result;
	}
	
	std::string startStr = value.substr(0, colonPos);
	std::string endStr = value.substr(colonPos + 1);
	
	char* endptr;
	long startVal = std::strtol(startStr.c_str(), &endptr, 10);
	if (*endptr != '\0') {
		throw std::runtime_error("Invalid range format: " + value);
	}
	
	long endVal = std::strtol(endStr.c_str(), &endptr, 10);
	if (*endptr != '\0') {
		throw std::runtime_error("Invalid range format: " + value);
	}
	
	if (startVal > endVal) {
		throw std::runtime_error("Invalid range: start value is greater than end value in " + value);
	}
	
	for (long i = startVal; i <= endVal; ++i) {
		std::ostringstream oss;
		oss << i;
		result.push_back(oss.str());
	}
	return result;
}

std::vector<int> ValidateConfig::parsePortRange(const std::string &value) const {
	std::vector<int> result;
	size_t colonPos = value.find(':');
	if (colonPos == std::string::npos) {
		char* endptr;
		long port = std::strtol(value.c_str(), &endptr, 10);
		if (*endptr != '\0') {
			throw std::runtime_error("Invalid port format: " + value);
		}
		result.push_back(static_cast<int>(port));
		return result;
	}
	
	std::string startStr = value.substr(0, colonPos);
	std::string endStr = value.substr(colonPos + 1);
	
	char* endptr;
	long startPort = std::strtol(startStr.c_str(), &endptr, 10);
	if (*endptr != '\0') {
		throw std::runtime_error("Invalid port format in range: " + value);
	}
	
	long endPort = std::strtol(endStr.c_str(), &endptr, 10);
	if (*endptr != '\0') {
		throw std::runtime_error("Invalid port format in range: " + value);
	}
	
	if (startPort > endPort) {
		throw std::runtime_error("Invalid port range: start port is greater than end port in " + value);
	}
	
	for (long i = startPort; i <= endPort; ++i) {
		result.push_back(static_cast<int>(i));
	}
	return result;
}
