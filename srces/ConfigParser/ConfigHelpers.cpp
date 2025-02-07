/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ConfigHelpers.cpp                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 10:57:18 by skanna            #+#    #+#             */
/*   Updated: 2025/02/07 15:04:56 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ValidateConfig.hpp"

// ----------------- VALIDATION HELPERS -------------------- //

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

void ValidateConfig::validateRanges() {
	for (MapString::iterator it = _configOk.begin(); it != _configOk.end(); ++it) {
		const std::string key = it->first;
		std::vector<std::string> &values = it->second;

		bool hasRange = false;
		for (size_t i = 0; i < values.size(); ++i) {
			if (values[i].find(':') != std::string::npos) {
				hasRange = true;
				break;
			}
		}
		if (!hasRange)
			continue;
		
		// if there's a range, expand
		std::vector<std::string> expandedValues;
		std::vector<int> numericValues;
		
		for (size_t i = 0; i < values.size(); ++i) {
			const std::string &token = values[i];
			if (token.find(':') != std::string::npos) {
			// handle ranges	
				std::vector<long> numbers = parseRange(token);
				for (size_t j = 0; j < numbers.size(); ++j) {
					std::ostringstream oss;
					oss << numbers[j];
					expandedValues.push_back(oss.str());
					numericValues.push_back(static_cast<int>(numbers[j]));
				}
			} else {
				// handle single
				expandedValues.push_back(token);
				numericValues.push_back(std::atoi(token.c_str()));
			}
		}
		// store the expanded values
		_configOk[key] = expandedValues;
		_configOkInt[key] = numericValues;
	}
}

// le faire plutot dans HttpServer car etat des ports peut changer avant d'init sockets dans HttpServer
// bool ValidateConfig::isPortAvailable(int port) const {
// 	int sock = socket(AF_INET, SOCK_STREAM, 0);
// 	if (sock < 0) {
// 		return (false);
// 	}
// 	struct sockaddr_in addr;
// 	addr.sin_family = AF_INET;
// 	addr.sin_addr.s_addr = INADDR_ANY;
// 	addr.sin_port = htons(port);
// 	int res = bind(sock, (struct sockaddr *)&addr, sizeof(addr));
// 	close(sock);
// 	return (res == 0);
// }

void ValidateConfig::validatePorts() {
    MapString::iterator it = _configOk.find("PORTS");
    if (it == _configOk.end() || it->second.empty()) {
        throw std::runtime_error("The key PORTS should exist and have at least one value.");
    }
    std::vector<int> validPorts;
    std::vector<std::string> validPortsStr;
    
    for (size_t i = 0; i < it->second.size(); ++i) {
        const std::string& token = it->second[i];
        std::vector<int> rangePorts;
		char* endptr;
        long port = std::strtol(token.c_str(), &endptr, 10);
		if (*endptr == '\0') {
			rangePorts.push_back(static_cast<int>(port));
		}

        for (size_t j = 0; j < rangePorts.size(); ++j) {
            int port = rangePorts[j];
            // ignore invalid ports, only push the valid ones
			
            if (port >= 1024 && port <= 65535) {
                validPorts.push_back(port);
                std::ostringstream oss;
                oss << port;
                validPortsStr.push_back(oss.str());
            }
        }
    }
	
    if (validPorts.empty()) {
        throw std::runtime_error("No valid PORTS in the config file.");
    }
	// store only valid ports in the config map
    _configOk["PORTS"] = validPortsStr;
    _configOkInt["PORTS"] = validPorts;
}

// --------------  PARSING HELPERS ---------------- //

std::vector<long> ValidateConfig::parseRange(const std::string &value) const {
	std::vector<long> result;
	size_t colonPos = value.find(':');
	if (colonPos == std::string::npos) {
		char* endptr;
		long number = std::strtol(value.c_str(), &endptr, 10);
		if (*endptr != '\0') {
			throw std::runtime_error("Invalid format: " + value);
		}
		result.push_back(number);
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
		result.push_back(i);
	}
	return (result);
}
