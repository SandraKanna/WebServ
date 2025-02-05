/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ConfigHelpers.cpp                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 10:57:18 by skanna            #+#    #+#             */
/*   Updated: 2025/02/05 11:17:51 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ValidateConfig.hpp"

// ----------------- Validation helpers -------------------- //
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
	if (segmentCount != 3) {
		return (false);
	}
	segments[3] = ip.substr(startPos);
	for (int i = 0; i < 4; ++i) {
		int num = std::atoi(segments[i].c_str());
		if (num < 0 || num > 255) {
			return (false);
		}
	}
	return (true);
}

void ValidateConfig::validatePorts() {
	MapString::iterator it = _configOk.find("PORTS");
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
}

// --------------  Parsing helpers ---------------- //

std::vector<std::string> ValidateConfig::parseRange(const std::string &value) const {
	std::vector<std::string> result;
	size_t colonPos = value.find(':');
	if (colonPos == std::string::npos) {
		result.push_back(value);
		return (result);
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
	return (result);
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
		return (result);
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
	return (result);
}
