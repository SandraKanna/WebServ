/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ConfigHelpers.cpp                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 10:57:18 by skanna            #+#    #+#             */
/*   Updated: 2025/03/03 14:20:50 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ValidateConfig.hpp"

// ----------------- VALIDATION METHODS -------------------- //

void ValidateConfig::validateRanges() {
	for (MapString::iterator it = _configOk.begin(); it != _configOk.end(); ++it) {
		const std::string key = it->first;
		std::vector<std::string> &values = it->second;
		if (!hasRange(values)) {
			continue; // check next value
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
				expandedValues.push_back(token);
				numericValues.push_back(static_cast<int>(value));
			}
		}
		// store the expanded values
		_configOk[key] = expandedValues;
		_configOkInt[key] = numericValues;
	}
}

bool ValidateConfig::isValidPath(const std::string &path) const {
	struct stat buffer;
	return (stat(path.c_str(), &buffer) == 0);
}
	
void ValidateConfig::validatePorts() {
	MapString::iterator ssl = _configOk.find("PORTS_SSL");
	bool no_ssl = (ssl == _configOk.end() || ssl->second.empty());
	MapString::iterator it = _configOk.find("PORTS");
	if (it == _configOk.end() || it->second.empty()) {
		if (no_ssl || !isBool("ENABLE_SSL")) {
			throw std::runtime_error("The key PORTS should exist and have at least one value.");
		}
		return;
	}

	std::vector<int> validPorts;
	std::vector<std::string> validPortsStr;
	for (size_t i = 0; i < it->second.size(); ++i) {
		const std::string& token = it->second[i];
		std::vector<int> rangePorts;
		char* endptr;
		long port = std::strtol(token.c_str(), &endptr, 10);
		if (*endptr == '\0') {
			rangePorts.push_back(static_cast<u_int16_t>(port));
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

	if (validPorts.empty() && !isBool("ENABLE_SSL")) {
		throw std::runtime_error("No valid PORTS in the config file.");
	}
	// store only valid ports in the config map
	_configOk["PORTS"] = validPortsStr;
	_configOkInt["PORTS"] = validPorts;
}

void ValidateConfig::validateSSLPorts() {
	MapString::iterator it = _configOk.find("PORTS_SSL");
	if (it == _configOk.end() || it->second.empty()) {
		if (isBool("ENABLE_SSL")) {
			throw std::runtime_error("The key PORTS_SSL should exist and have at least one value.");
			
		}
		return;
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
	
	if (validPorts.empty() && isBool("ENABLE_SSL")) {
		throw std::runtime_error("No valid PORTS_SSL in the config file.");
	}
	// store only valid ports in the config map
	_configOk["PORTS_SSL"] = validPortsStr;
	_configOkInt["PORTS_SSL"] = validPorts;
	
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
		bool needsNum = (key.find("MIN") != std::string::npos ||
						key.find("MAX") != std::string::npos ||
						key.find("SIZE") != std::string::npos ||
						key.find("TIME") != std::string::npos ||
						key.find("BUFFER") != std::string::npos);

		for (size_t i = 0; i < strValues.size(); ++i) {
			MapString::const_iterator it = _configOk.find(key);
			if (it->second.empty()) {
				throw std::runtime_error("Empty config parameter at: " + key);
			}
			
			char* endptr;
			long number = std::strtol(it->second[i].c_str(), &endptr, 10);
			if (*endptr != '\0') {

				if (needsNum) {
					throw std::runtime_error("Invalid config parameter at: " + key);
				}
				else {
					continue;
				}
			}
			if (number < 0 || number > INT_MAX) {
				throw std::runtime_error("Invalid value at: " + key);
			}
			_configOkInt[key].push_back(static_cast<int>(number));
		}
	}
}

void ValidateConfig::checkRequiredConfig() {
	static const char* requiredKeys[] = {
		"REQUEST_TIME_OUT", "KEEP_ALIVE_TIMEOUT",
		"ENABLE_SSL", "SSL_CERTIFICATE", "SSL_CERTIFICATE_KEY",
		"DOCUMENT_ROOT", "ENABLE_DIRECTORY_LISTING", "ENABLE_GZIP", "GZIP_TYPES",
		"ERROR_PAGES_401", "ERROR_PAGES_403", "ERROR_PAGES_404",
		"ERROR_PAGES_405", "ERROR_PAGES_418", "ERROR_PAGES_500",
		"ENABLE_CACHE", "MAX_CACHE_SIZE", "MAX_AGE", "EPOLL_TIMEOUT"
	};

	const size_t requiredCount = sizeof(requiredKeys) / sizeof(requiredKeys[0]);

	std::vector<std::string> missingKeys;

	for (size_t i = 0; i < requiredCount; ++i) {
		if (_configOk.find(requiredKeys[i]) == _configOk.end()) {
			missingKeys.push_back(requiredKeys[i]);
		}
	}

	if (!missingKeys.empty()) {
		std::ostringstream errMsg;
		errMsg << "Missing required configuration parameters: ";
		for (size_t i = 0; i < missingKeys.size(); ++i) {
			errMsg << missingKeys[i] << " ";
		}
		throw std::runtime_error(errMsg.str());
	}
}
