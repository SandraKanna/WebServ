/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerConfig.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/28 12:04:33 by sandra            #+#    #+#             */
/*   Updated: 2025/01/31 14:50:36 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ServerConfig.hpp"

// ------------ Constructor and Destructor ----------------- //
ServerConfig::ServerConfig(const std::string &filename) {
	_filename = filename;
}

ServerConfig::~ServerConfig() {
	for (std::map<std::string, ConfigValue*>::iterator it = _configData.begin(); it != _configData.end(); ++it) {
		delete it->second;
	}
}

// ----------------------- main parsing and data storage ----------------- //
void ServerConfig::parse() {
	std::ifstream file(_filename.c_str());
	if (!file.is_open()) {
		throw std::runtime_error("Unable to open the .conf file");
	}

	std::string line;
	while (std::getline(file, line)) {
		trim(line);
		if (line.empty() || line[0] == '#') {
			continue;
		}
		size_t equalsPos = line.find('=');
		if (equalsPos == std::string::npos) {
			throw std::runtime_error("Invalid configuration in line: " + line);
		}

		std::string key = line.substr(0, equalsPos);
		std::string value = line.substr(equalsPos + 1);
		trim(key);
		trim(value);
		if (!value.empty() && value[value.length() - 1] == ';') {
			value.erase(value.length() - 1, 1);
		}
		storeConfigValue(key, value);
	}
	validateConfig();
}

void ServerConfig::storeConfigValue(const std::string &key, const std::string &value) {
	ConfigValue* configValue = NULL;
	if (!parseValues(value, configValue)) {
		throw std::runtime_error("Invalid value format for key: " + key);
	}
	if (key == "PORTS") {
		StringListVal* portsConfig = dynamic_cast<StringListVal*>(configValue);
		if (portsConfig) {
			std::vector<std::string> portStrings = portsConfig->getValue();
			std::vector<u_int16_t> allPorts;
			for (size_t i = 0; i < portStrings.size(); ++i) {
				std::vector<u_int16_t> rangePorts = parsePortRange(portStrings[i]);
				allPorts.insert(allPorts.end(), rangePorts.begin(), rangePorts.end());
			}
			configValue = new IntListVal(allPorts);
		}
	}
	_configData[key] = configValue;
}

// --------------------------- parse helpers ------------------------ //
bool ServerConfig::parseValues(const std::string &value, ConfigValue* &configValue) {
	//handle lists
	if (value[0] == '{' && value[value.length() - 1] == '}') {
		configValue = new StringListVal(parseStringList(value));
		return true;
	}
	// handle int
	char* endPtr;
	long int num = std::strtol(value.c_str(), &endPtr, 10);
	if (*endPtr == '\0') {
		configValue = new IntVal(static_cast<int>(num));
		return true;
	}
	// handle IP
	if (isValidIpAddress(value)) {
		configValue = new StringVal(value);
		return true;
	}
	// handle string
	configValue = new StringVal(value);
	return true;
}

std::vector<std::string> ServerConfig::parseStringList(const std::string &value) const {
	std::vector<std::string> list;
	std::string items = value.substr(1, value.length() - 2);
	std::istringstream stream(items);
	std::string item;
	while (std::getline(stream, item, ',')) {
		trim(item);
		list.push_back(item);
	}
	return list;
}

std::vector<u_int16_t> ServerConfig::parsePortRange(const std::string &value) const {
	std::vector<u_int16_t> ports;
	
	size_t colonPos = value.find(':');
	if (colonPos != std::string::npos) {
		// handle range
		std::string startStr = value.substr(0, colonPos);
		std::string endStr = value.substr(colonPos + 1);

		char* endptr;
		u_int16_t startPort = static_cast<u_int16_t>(std::strtol(startStr.c_str(), &endptr, 10));
		u_int16_t endPort = static_cast<u_int16_t>(std::strtol(endStr.c_str(), &endptr, 10));

		if (*endptr != '\0') {
			throw std::runtime_error("Invalid port format in range.");
		}
		for (u_int16_t port = startPort; port <= endPort; ++port) {
			ports.push_back(port);
		}
	} 
	else {
		// handle single value
		char* endptr;
		u_int16_t port = static_cast<u_int16_t>(std::strtol(value.c_str(), &endptr, 10));
		if (*endptr != '\0') {
			throw std::runtime_error("Invalid port format.");
		}
		ports.push_back(port);
	}

	return (ports);
}

void ServerConfig::trim(std::string &str) const {
	// clean comments
	size_t commentPos = str.find("//");
	if (commentPos != std::string::npos) {
		str = str.substr(0, commentPos); // Eliminar todo después del comentario
	}
	// clean quotes
	std::string::size_type pos = 0;
	while ((pos = str.find('"', pos)) != std::string::npos) {
		str.erase(pos, 1);
	}
	// clean beg whites
	size_t first = str.find_first_not_of(" \t");
	if (first == std::string::npos) {
		str.clear();
		return;
	}
	// clean end whites
	size_t last = str.find_last_not_of(" \t");
	str = str.substr(first, (last - first + 1));
}

// ----------------------- validations and checks ----------------- //
bool ServerConfig::isValidPath(const std::string &path) {
	struct stat buffer;
	return (stat(path.c_str(), &buffer) == 0);
}

bool ServerConfig::isValidIpAddress(const std::string &ip) const {
	// check for usual format xxx.xxx.xxx.xxx
	std::string segments[4];
	size_t pos = 0;
	int segmentCount = 0;
	size_t startPos = 0;

	while ((pos = ip.find('.', startPos)) != std::string::npos && segmentCount < 4) {
		segments[segmentCount++] = ip.substr(startPos, pos - startPos);
		startPos = pos + 1;
	}
	segments[3] = ip.substr(startPos);

	// validate segment is between 0 and 255
	for (int i = 0; i < 4; ++i) {
		int num = std::atoi(segments[i].c_str());
		if (num < 0 || num > 255) {
			return (false);
		}
	}
	return true;
}

void ServerConfig::validateConfig() {
	// check ports
	StringListVal* portsConfig = (StringListVal*)_configData["PORTS"];
	if (portsConfig == NULL || portsConfig->getValue().empty()) {
		throw std::runtime_error("No valid ports specified.");
	}

	// check DOCUMENT_ROOT path
	StringVal* docRootConfig = (StringVal*)_configData["DOCUMENT_ROOT"];
	if (docRootConfig == NULL || !isValidPath(docRootConfig->getValue())) {
		throw std::runtime_error("DOCUMENT_ROOT path does not exist.");
	}
	
	// check conexions
	IntVal* maxConnectionsConfig = (IntVal*)_configData["MAX_CONNECTIONS"];
	if (maxConnectionsConfig == NULL || maxConnectionsConfig->getValue() < 1) {
		throw std::runtime_error("MAX_CONNECTIONS must be greater than 0.");
	}
	if (maxConnectionsConfig->getValue() > FD_SETSIZE) {
		std::ostringstream oss;
		oss << FD_SETSIZE;
		throw std::runtime_error("MAX_CONNECTIONS exceeds FD_SETSIZE (" + oss.str() + ").");
	}
}

// ------------------------- Getters ----------------------------- //
std::string ServerConfig::getIpAddress() const {
	StringVal* ipAddressConfig = (StringVal*)_configData.at("IP_ADDRESS");
	return (ipAddressConfig ? ipAddressConfig->getValue() : "");
}

std::string ServerConfig::getDocumentRoot() const {
	StringVal* docRootConfig = (StringVal*)_configData.at("DOCUMENT_ROOT");
	return (docRootConfig ? docRootConfig->getValue() : "");
}

int ServerConfig::getMaxConnections() const {
	IntVal* maxConnectionsConfig = (IntVal*)_configData.at("MAX_CONNECTIONS");
	return maxConnectionsConfig ? maxConnectionsConfig->getValue() : 0;
}

std::vector<u_int16_t> ServerConfig::getPorts() const {
	std::map<std::string, ConfigValue*>::const_iterator it = _configData.find("PORTS");
	if (it == _configData.end()) {
		std::cerr << "Error: PORTS key not found in configuration!" << std::endl;
		return std::vector<u_int16_t>();  // return empty vector
	}

	IntListVal* portsConfig = dynamic_cast<IntListVal*>(it->second);
	if (portsConfig == NULL) {
		std::cerr << "Error: PORTS value is not of expected type IntListVal!" << std::endl;
		return std::vector<u_int16_t>();
	}

	return (portsConfig->getValue());
}

bool ServerConfig::isSSLEnabled() const {
	IntVal* sslConfig = (IntVal*)_configData.at("ENABLE_SSL");
	return (sslConfig && sslConfig->getValue() == 1);
}

std::string ServerConfig::getSSLCertificate() const {
	StringVal* sslCertConfig = (StringVal*)_configData.at("SSL_CERTIFICATE");
	return (sslCertConfig ? sslCertConfig->getValue() : "");
}

std::map<std::string, ConfigValue*> ServerConfig::getConfig() const {
return (_configData);
}
 