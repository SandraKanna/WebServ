/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerConfig.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/28 21:12:06 by sandra            #+#    #+#             */
/*   Updated: 2025/01/31 12:22:39 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once


# include <iomanip>
#include <fstream>
#include <sstream>
# include <cstdlib>
# include <stdexcept>
#include <cctype>
#include <map>
#include <sys/stat.h>
#include <climits>
#include <set>
#include "ValueConfig.hpp"

//canonical??

class ServerConfig {
public:
    explicit ServerConfig(const std::string &filename);
    ~ServerConfig();
	
    void parse();
	// Getters
    std::string getIpAddress() const;
    std::vector<u_int16_t> getPorts() const;
    std::string getDocumentRoot() const;
    int getMaxConnections() const;
    bool isSSLEnabled() const;
    std::string getSSLCertificate() const;
    std::map<std::string, ConfigValue*> getConfig() const;

private:
    std::string _filename;
    std::map<std::string, ConfigValue*> _configData;

    bool parseValues(const std::string &value, ConfigValue* &configValue);
    std::vector<std::string> parseStringList(const std::string &value) const;
    // std::vector<u_int16_t> ServerConfig::parsePortRange(const std::string &value) const;
    void trim(std::string &str) const;
    void storeConfigValue(const std::string &key, const std::string &value);
    
    // validation methods
    void validateConfig();
    bool isValidPort(u_int16_t port) const;
    bool isValidPath(const std::string &path);
    void validateConnections() const;
	bool isValidIpAddress(const std::string &ip) const;

	
};
