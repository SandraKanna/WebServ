/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ValidateConfig.hpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/04 21:15:12 by sandra            #+#    #+#             */
/*   Updated: 2025/02/05 14:02:58 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "Style.hpp"

class ValidateConfig {
public:
	ValidateConfig(const MapString & rawConfig);
	ValidateConfig(const ValidateConfig &other);
	~ValidateConfig();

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

	void validate();
	bool isValidPath(const std::string &path) const;
	bool isValidIpAddress(const std::string &ip) const;
	void validateRanges();
	std::vector<std::string> parseRange(const std::string &value) const;
	std::vector<int> parsePortRange(const std::string &value) const;
	std::vector<long> parseLongRange(const std::string &value) const ;
	
	// Empecher l'assignation et l'init sans parametres
	ValidateConfig();
	ValidateConfig &operator=(const ValidateConfig &other);
};
