/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ValidateConfig.hpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/04 21:15:12 by sandra            #+#    #+#             */
/*   Updated: 2025/02/04 23:15:56 by sandra           ###   ########.fr       */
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

class ValidateConfig {
public:
	explicit ValidateConfig(const std::map<std::string, std::vector<std::string> >& rawConfig);
	~ValidateConfig();

	void validate();

	// Getters
	int getInt(const std::string &key) const;
	std::string getString(const std::string &key) const;
	std::vector<int> getIntList(const std::string &key) const;
	std::vector<std::string> getStringList(const std::string &key) const;
	const std::map<std::string, std::vector<std::string> >& getConfig() const;

private:
	std::map<std::string, std::vector<std::string> > _rawConfig;
	std::map<std::string, std::vector<std::string> > _configOk;
	std::map<std::string, std::vector<int> > _configOkInt;

	bool isValidPath(const std::string &path) const;
	bool isValidIpAddress(const std::string &ip) const;
	std::vector<std::string> parseRange(const std::string &value) const;
	std::vector<int> parsePortRange(const std::string &value) const;
};
