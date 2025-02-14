/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ValidateConfig.cpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/04 21:12:36 by sandra            #+#    #+#             */
/*   Updated: 2025/02/14 16:40:23 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ValidateConfig.hpp"

ValidateConfig::ValidateConfig(const MapString& rawConfig)
	: _rawConfig(rawConfig)
{
	_configOk = _rawConfig;
	validate();
}

ValidateConfig::ValidateConfig(const ValidateConfig &other) 
: _rawConfig(other._rawConfig)
, _configOk(other._configOk)
, _configOkInt(other._configOkInt) {}

ValidateConfig::~ValidateConfig() {}


void ValidateConfig::validateNumericValues() {
	for (MapString::iterator it = _configOk.begin(); it != _configOk.end(); ++it) {
		const std::string& key = it->first;
		const std::vector<std::string>& values = it->second;

		for (size_t i = 0; i < values.size(); ++i) {
			// const std::string& value = values[i];
			long value = 0;
			try {
				// value = getInt(key);

				MapString::const_iterator it = _configOk.find(key);
				if (it == _configOk.end() || it->second.empty()) {
					throw std::runtime_error("Key not found: " + key);
				}
				char* endptr;
				value = std::strtol(it->second[0].c_str(), &endptr, 10);
				if (*endptr != '\0') {
					throw std::runtime_error("Value for key " + key + " is not a valid integer.");
				}
			} catch (const std::runtime_error& e) {
				continue;
			}
			if (value < 0 || value > INT_MAX) {
				throw std::runtime_error("Value for key " + key + " is not a positive integer."); 
			}
			else {
				std::cerr << "Debug num values pushing: " << value << std::endl;
				_configOkInt[key].push_back(static_cast<int>(value));
			}
		}
	}
}

// Check the required config data to initialize the server
void ValidateConfig::validate() {
	
	// --- Required: check general ranges are correct ---
	validateRanges();

	// --- Required: check that all single numbers are positive ---
	validateNumericValues();

	// --- Required: check valid PORTS ---
	validatePorts();

	// --- Required: DOCUMENT_ROOT has valid path ---
	MapString::iterator it = _configOk.find("DOCUMENT_ROOT");
	if (it == _configOk.end() || it->second.empty() || !isValidPath(it->second[0])) {
		throw std::runtime_error("DOCUMENT_ROOT is not defined or the path does not exist.");
	}
	// --- Required: valid IP address ---
	it = _configOk.find("IP_ADDRESS");
	if (it->second.empty() || !isValidIpAddress(it->second[0])) {
		throw std::runtime_error("Invalid format for IP_ADDRESS");
	}
	// --- Required: MAX_CONNECTIONS need to be defined ---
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
	// --- Required: MAX_PACKET_SIZE need to be defined ---
	it = _configOk.find("MAX_PACKET_SIZE");
	if (it == _configOk.end() || it->second.empty()) {
		// Assign default value if not defined
		_configOk["MAX_PACKET_SIZE"].push_back("1024");
		it = _configOk.find("MAX_PACKET_SIZE");
	}
		

	//add check: BUFFER_SIZE = 16384;	 
	//add check: CGI_BUFFER_SIZE = 8192;   
}



// ----------------- GETTERS -------------------- //

int ValidateConfig::getInt(const std::string &key) const {
	MapString::const_iterator it = _configOk.find(key);
	if (it == _configOk.end() || it->second.empty()) {
		throw std::runtime_error("Key not found: " + key);
	}
	char* endptr;
	long value = std::strtol(it->second[0].c_str(), &endptr, 10);
	if (*endptr != '\0') {
		throw std::runtime_error("Value for key " + key + " is not a valid integer.");
	}
	return (static_cast<int>(value));
}

std::string ValidateConfig::getString(const std::string &key) const {
	MapString::const_iterator it = _configOk.find(key);
	if (it == _configOk.end() || it->second.empty()) {
		throw std::runtime_error("Key not found: " + key);
	}
	return (it->second[0]);
}

std::vector<u_int16_t> ValidateConfig::getPorts() const {
	MapInt::const_iterator it = _configOkInt.find("PORTS");
	if (it == _configOkInt.end()) {
		throw std::runtime_error("Key not found: PORTS");
	}
	std::vector<u_int16_t> result;
	for (size_t i = 0; i < it->second.size(); ++i) {
		result.push_back(static_cast<u_int16_t>(it->second[i]));
	}
	return (result);
}

std::vector<int> ValidateConfig::getIntList(const std::string &key) const {
	MapInt::const_iterator it = _configOkInt.find(key);
	if (it == _configOkInt.end()) {
		throw std::runtime_error("Key not found: " + key);
	}
	return (it->second);
}

std::vector<std::string> ValidateConfig::getStringList(const std::string &key) const {
	MapString::const_iterator it = _configOk.find(key);
	if (it == _configOk.end()) {
		throw std::runtime_error("Key not found: " + key);
	}
	return (it->second);
}

const MapString& ValidateConfig::getConfig() const {
	return (_configOk);
}

const MapInt& ValidateConfig::getConfigInt() const {
	return (_configOkInt);
}

// ----------------- SETTERS -------------------- //
void ValidateConfig::setPorts(const std::vector<u_int16_t> &ports) {
	_configOkInt["PORTS"] = std::vector<int>(ports.begin(), ports.end());
}