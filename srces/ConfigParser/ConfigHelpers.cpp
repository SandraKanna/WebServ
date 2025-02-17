/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ConfigHelpers.cpp                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 10:57:18 by skanna            #+#    #+#             */
/*   Updated: 2025/02/17 11:22:07 by pdeson           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ValidateConfig.hpp"

// ----------------- VALIDATION METHODS -------------------- //

void ValidateConfig::validateRanges() {
	for (MapString::iterator it = _configOk.begin(); it != _configOk.end(); ++it) {
		const std::string key = it->first;
		std::vector<std::string> &values = it->second;
		if (!hasRange(values)) {
			continue;
		}
		
		std::vector<std::string> expandedValues;
		std::vector<int> numericValues;
		for (size_t i = 0; i < values.size(); ++i) {
			const std::string &token = values[i];
			if (token.find(':') != std::string::npos) {
			// handle ranges	
				std::vector<int> numbers = parseRange(token);
				for (size_t j = 0; j < numbers.size(); ++j) {
					if (numbers[j] < 0 || numbers[j] > INT_MAX) {
						continue; // Skip invalid values
					}
					std::ostringstream oss;
					oss << numbers[j];
					expandedValues.push_back(oss.str());
					numericValues.push_back(numbers[j]);
				}
			} else {
				// handle single
				long value = std::strtol(token.c_str(), NULL, 10);
				if (value < 0 || value > INT_MAX) {
					continue; // Skip invalid values
				}
				// std::cerr << "Debug single value pushed: " << token << std::endl;
				expandedValues.push_back(token);
				numericValues.push_back(static_cast<int>(value));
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
        throw std::runtime_error("No valid PORTS_SSL in the config file.");
    }
	// store only valid ports in the config map
    _configOk["PORTS_SSL"] = validPortsStr;
    _configOkInt["PORTS_SSL"] = validPorts;
}

// --------------  PARSING HELPERS ---------------- //

std::vector<int> ValidateConfig::parseRange(const std::string &value) const {
	std::vector<int> result;
	size_t colonPos = value.find(':');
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
	
	if (startVal < 0 || startVal > INT_MAX || endVal < 0 || endVal > INT_MAX) {
		throw std::runtime_error("Invalid value in range: " + value);
	}
	
	// If everything is fine, expand the range
	for (long i = startVal; i <= endVal; ++i) {
		result.push_back(static_cast<int>(i));
	}
	return (result);
}

// --------------  NUMERIC VALUES PARSING HELPERS ---------------- //

bool ValidateConfig::hasRange(std::vector<std::string> const &values) const {
	for (size_t i = 0; i < values.size(); ++i) {
		if (values[i].find(':') != std::string::npos) {
			return (true);
		}
	}
	return (false);
}

std::vector<int> ValidateConfig::parseRange(const std::string &value) const {
	std::vector<int> result;
	size_t colonPos = value.find(':');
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
	
	if (startVal < 0 || startVal > INT_MAX || endVal < 0 || endVal > INT_MAX) {
		throw std::runtime_error("Invalid value in range: " + value);
	}
	
	// If everything is fine, expand the range
	for (long i = startVal; i <= endVal; ++i) {
		result.push_back(static_cast<int>(i));
	}
	return (result);
}

void ValidateConfig::validateSingleValues() {
	for (MapString::iterator it = _configOk.begin(); it != _configOk.end(); ++it) {
		const std::string& key = it->first;
		const std::vector<std::string>& strValues = it->second;

		for (size_t i = 0; i < strValues.size(); ++i) {
			MapString::const_iterator it = _configOk.find(key);
			if (it->second.empty()) {
				// continue;
				throw std::runtime_error("Empty config parameter at: " + key);
			}
			char* endptr;
			long number = std::strtol(it->second[i].c_str(), &endptr, 10);
			if (*endptr != '\0') {
				continue;
			}
			if (number < 0 || number > INT_MAX) {
				// continue;
				throw std::runtime_error("Invalid value at: " + key);
			}
			_configOkInt[key].push_back(static_cast<int>(number));
		}
	}
}
