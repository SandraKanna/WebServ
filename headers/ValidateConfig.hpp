/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ValidateConfig.hpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/04 21:15:12 by sandra            #+#    #+#             */
/*   Updated: 2025/02/05 10:52:11 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include <string>
#include <iostream>
#include <map>
#include <vector>
#include <stdexcept>
#include <cstdlib>
#include <sstream>
#include <sys/stat.h>
#include <sys/select.h> // FD_SETSIZE
#include <limits> // std::numeric_limits

typedef std::map<std::string, std::vector<std::string> > MapString;
typedef std::map<std::string, std::vector<int> > MapInt;

class ValidateConfig {
public:
	explicit ValidateConfig(const MapString & rawConfig);
	~ValidateConfig();

	void validate();
	void validatePorts();

	// Getters
	int getInt(const std::string &key) const;
	std::string getString(const std::string &key) const;
	std::vector<u_int16_t> getPorts() const;
	std::vector<int> getIntList(const std::string &key) const;
	std::vector<std::string> getStringList(const std::string &key) const;
	const MapString& getConfig() const;

private:
	MapString _rawConfig;
	MapString _configOk;
	std::map<std::string, std::vector<int> > _configOkInt;

	bool isValidPath(const std::string &path) const;
	bool isValidIpAddress(const std::string &ip) const;
	std::vector<std::string> parseRange(const std::string &value) const;
	std::vector<int> parsePortRange(const std::string &value) const;
};
