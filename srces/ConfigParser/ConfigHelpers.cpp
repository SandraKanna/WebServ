/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ConfigHelpers.cpp                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 10:57:18 by skanna            #+#    #+#             */
/*   Updated: 2025/02/14 16:34:52 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ValidateConfig.hpp"

// ----------------- VALIDATION HELPERS -------------------- //

bool ValidateConfig::isValidPath(const std::string &path) const {
	struct stat buffer;
	return (stat(path.c_str(), &buffer) == 0);
}

// on n'accepte que localhost pour WebServ
bool ValidateConfig::isValidIpAddress(const std::string &ip) const {
	return (ip == "127.0.0.1");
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
		if (!hasRange) {
			continue;
		}
		std::vector<std::string> expandedValues;
		std::vector<int> numericValues;
		
		for (size_t i = 0; i < values.size(); ++i) {
			const std::string &token = values[i];
			if (token.find(':') != std::string::npos) {
			// handle ranges	
				std::vector<long> numbers = parseRange(token);
				for (size_t j = 0; j < numbers.size(); ++j) {
					if (numbers[j] < 0 || numbers[j] > INT_MAX) {
						std::cerr << "Debug validate range: invalid " << std::endl;
						continue; // Skip invalid values
					}
					std::ostringstream oss;
					oss << numbers[j];
					expandedValues.push_back(oss.str());
					numericValues.push_back(static_cast<int>(numbers[j]));
				}
			} else {
				// handle single
				
				long value = std::strtol(token.c_str(), NULL, 10);
				std::cerr << "Debug single value: " << value << std::endl;
				if (value < 0 || value > INT_MAX) {
					continue; // Skip invalid values
				}
				std::cerr << "Debug single value pushed: " << token << std::endl;
				expandedValues.push_back(token);
				numericValues.push_back(static_cast<int>(value));
				// numericValues.push_back(std::atoi(token.c_str()));
			}
		}
		// store the expanded values
		_configOk[key] = expandedValues;
		_configOkInt[key] = numericValues;
	}
}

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
		if (number < 0 || number > INT_MAX) {
			throw std::runtime_error("Value exceeds INT_MAX: " + value);
		}
		result.push_back(number);
		return result;
	}
	std::cerr << "Debug parseRange value: " << value << std::endl;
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
		throw std::runtime_error("Range values exceed INT_MAX: " + value);
	}
	
	// If everything is fine, expand the range
	for (long i = startVal; i <= endVal; ++i) {
		if (i > INT_MAX) {
			break;
		}
		result.push_back(i);
	}

	return (result);
}
