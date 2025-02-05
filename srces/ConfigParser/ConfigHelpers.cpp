/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ConfigHelpers.cpp                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 10:57:18 by skanna            #+#    #+#             */
/*   Updated: 2025/02/05 14:03:00 by skanna           ###   ########.fr       */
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
				std::vector<long> numbers = parseLongRange(token);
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

// --------------  PARSING HELPERS ---------------- //

std::vector<std::string> ValidateConfig::parseRange(const std::string &value) const {
	std::vector<long> numbers = parseLongRange(value);
	std::vector<std::string> result;
	for (size_t i = 0; i < numbers.size(); ++i) {
		std::ostringstream oss;
		oss << numbers[i];
		result.push_back(oss.str());
	}
	return (result);
}

std::vector<int> ValidateConfig::parsePortRange(const std::string &value) const {
	std::vector<long> numbers = parseLongRange(value);
	std::vector<int> result;
	for (size_t i = 0; i < numbers.size(); ++i) {
		result.push_back(static_cast<int>(numbers[i]));
	}
	return (result);
}

std::vector<long> ValidateConfig::parseLongRange(const std::string &value) const {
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
