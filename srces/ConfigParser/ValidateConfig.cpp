/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ValidateConfig.cpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/04 21:12:36 by sandra            #+#    #+#             */
/*   Updated: 2025/03/03 14:18:48 by skanna           ###   ########.fr       */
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

// Check the required config data to initialize the server
void ValidateConfig::validate() {
	// --- Required: check empty variables and single numbers (positive ints) ---
	validateSingleValues();
	
	// --- Required: check ranges are correct and expand ---
	validateRanges();

	// --- Required: check valid PORTS ---
	validatePorts();
	validateSSLPorts();

	// --- required variables to start server: 
	// MapString::iterator it = _configOk.find("PORTS_SSL");
	checkRequiredConfig();
	
	// --- Required: DOCUMENT_ROOT has valid path ---
	MapString::iterator itStr = _configOk.find("DOCUMENT_ROOT");
	if (!isValidPath(itStr->second[0])) {
		throw std::runtime_error("DOCUMENT_ROOT path does not exist.");
	}
	
	// --- Required: valid IP address has to be localhost for webserv ---
	MapString::const_iterator ip = _configOk.find("IP_ADDRESS");
	if (ip != _configOk.end()) {
		itStr = _configOk.find("IP_ADDRESS");
		if ((itStr->second[0]) != "127.0.0.1") {
			throw std::runtime_error("Invalid IP_ADDRESS");
		}
	}
	else {
		std::clog << CYAN "Assigning default IP_ADDRESS to localhost" DEFAULT << std::endl;
		_configOk["IP_ADDRESS"].push_back("127.0.0.1");
	}
	
	// --- Required: MAX_CONNECTIONS need to be defined ---
	MapInt::iterator it = _configOkInt.find("MAX_CONNECTIONS");
	if (it == _configOkInt.end()) {
		std::clog << CYAN "Assigning default MAX_CONNECTIONS value: 1024" DEFAULT << std::endl;
		_configOk["MAX_CONNECTIONS"].push_back("1024");
		_configOkInt["MAX_CONNECTIONS"].push_back(1024);
		it = _configOkInt.find("MAX_CONNECTIONS");
	} else {
		if (it->second[0] > FD_SETSIZE) {
			throw std::runtime_error("MAX_CONNECTIONS should be smaller than FD_SETSIZE.");
		}
	}
	
	// --- Required: MAX_REQUEST_SIZE need to be defined ---
	it = _configOkInt.find("MAX_REQUEST_SIZE");
	if (it == _configOkInt.end()) {
		// Assign default value if not defined
		std::clog << CYAN "Assigning default MAX_REQUEST_SIZE value: 1MB" DEFAULT << std::endl;
		_configOk["MAX_REQUEST_SIZE"].push_back("1048576");
		_configOkInt["MAX_REQUEST_SIZE"].push_back(1048576);
	} else {
		if (it->second[0] > 1048576) {
			throw std::runtime_error("MAX_REQUEST_SIZE exceeds the allowed value (1MB).");
		}
	}
	
	// --- Required: MAX_PACKET_SIZE need to be defined ---
	it = _configOkInt.find("MAX_PACKET_SIZE");
	if (it == _configOkInt.end()) {
		// Assign default value if not defined
		std::clog << CYAN "Assigning default MAX_PACKET_SIZE value: 1KB" DEFAULT << std::endl;
		_configOk["MAX_PACKET_SIZE"].push_back("1024");
		_configOkInt["MAX_PACKET_SIZE"].push_back(1024);
	} else {
		if (it->second[0] > 1048576) {
			throw std::runtime_error("MAX_PACKET_SIZE exceeds the allowed value (1MB).");
		}
	}
		
	// --- Required: BUFFER_SIZE need to be defined for epoll ---
	it = _configOkInt.find("BUFFER_SIZE");
	if (it == _configOkInt.end()) {
		// Assign default value if not defined
		std::clog << CYAN "Assigning default BUFFER_SIZE value: 16KB" DEFAULT << std::endl;
		_configOk["BUFFER_SIZE"].push_back("16384");
		_configOkInt["BUFFER_SIZE"].push_back(16384);
	} else {
		if (it->second[0] > 16384) {
			throw std::runtime_error("BUFFER_SIZE exceeds the allowed value (16KB).");
		}
	}
	
	// --- Required: MAX_EVENTS need to be defined for epoll ---
	it = _configOkInt.find("MAX_EVENTS");
	if (it == _configOkInt.end()) {
		// Assign default value if not defined
		std::clog << CYAN "Assigning default MAX_EVENTS value: 1024" DEFAULT << std::endl;
		_configOk["MAX_EVENTS"].push_back("1024");
		_configOkInt["MAX_EVENTS"].push_back(1024);
	} else {
		if (it->second[0] > 1024) {
			throw std::runtime_error("MAX_EVENTS exceeds the allowed value (1024).");
		}
	}

	// --- Required: MAX_CGI_OUTPUT_SIZE need to be defined for CGI ---
	it = _configOkInt.find("MAX_CGI_OUTPUT_SIZE");
	if (it == _configOkInt.end()) {
		// Assign default value if not defined
		std::clog << CYAN "Assigning default MAX_CGI_OUTPUT_SIZE value: 10MB" DEFAULT << std::endl;
		_configOk["MAX_CGI_OUTPUT_SIZE"].push_back("10485760");
		_configOkInt["MAX_CGI_OUTPUT_SIZE"].push_back(10485760);
	} else {
		if (it->second[0] < 1048576) {
			throw std::runtime_error("MAX_CGI_OUTPUT_SIZE is below the allowed minimum (1MB).");
		}
		if (it->second[0] > 10485760) {
			throw std::runtime_error("MAX_CGI_OUTPUT_SIZE exceeds the allowed value (10MB).");
		}
	}

	// --- Required: CGI_BUFFER_SIZE need to be defined for CGI ---
	it = _configOkInt.find("CGI_BUFFER_SIZE");
	if (it == _configOkInt.end()) {
		// Assign default value if not defined
		std::clog << CYAN "Assigning default CGI_BUFFER_SIZE value: 8KB" DEFAULT << std::endl;
		_configOk["CGI_BUFFER_SIZE"].push_back("8192");
		_configOkInt["CGI_BUFFER_SIZE"].push_back(8192);
	} else {
		if (it->second[0]  < 4096) {
			throw std::runtime_error("CGI_BUFFER_SIZE is below the allowed minimum (4KB).");
		}
		if (it->second[0] > 8192) {
			throw std::runtime_error("CGI_BUFFER_SIZE exceeds the allowed value (8KB).");
		}
	}
  
}


// ----------------- GETTERS -------------------- //

int ValidateConfig::getInt(const std::string &key) const {
	MapInt::const_iterator it = _configOkInt.find(key);
	if (it == _configOkInt.end() || it->second.empty()) {
		throw std::runtime_error("Key not found: " + key);
	}
	return (it->second[0]);
}

bool ValidateConfig::isBool(const std::string &key) const {
    MapString::const_iterator it = _configOk.find(key);
    if (it == _configOk.end()) {
        throw std::runtime_error("Key not found: " + key);
    }
    if (it->second[0] == "true") {
        return true;
    } else if (it->second[0] == "false") {
        return false;
    } else {
        throw std::runtime_error("Value for key " + key + " is not a valid boolean");
    }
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
	if (it == _configOkInt.end() || it->second.empty()) {
		return (std::vector<u_int16_t>());
	}
	std::vector<u_int16_t> result;
	for (size_t i = 0; i < it->second.size(); ++i) {
		result.push_back(static_cast<u_int16_t>(it->second[i]));
	}
	return (result);
}

std::vector<u_int16_t> ValidateConfig::getSSLPorts() const {
	MapInt::const_iterator it = _configOkInt.find("PORTS_SSL");
	if (it == _configOkInt.end()) {
		return (std::vector<u_int16_t>());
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

void ValidateConfig::setSSLPorts(const std::vector<u_int16_t> &ports) {
	_configOkInt["PORTS_SSL"] = std::vector<int>(ports.begin(), ports.end());
}
