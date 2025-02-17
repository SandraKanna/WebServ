/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ValidateConfig.hpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/04 21:15:12 by sandra            #+#    #+#             */
/*   Updated: 2025/02/17 11:14:40 by pdeson           ###   ########.fr       */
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
		bool isBool(const std::string &key) const;
		std::string getString(const std::string &key) const;
		std::vector<u_int16_t> getPorts() const;
		std::vector<u_int16_t> getSSLPorts() const;
		std::vector<int> getIntList(const std::string &key) const;
		std::vector<std::string> getStringList(const std::string &key) const;
		const MapString& getConfig() const;
		const MapInt& getConfigInt() const;
		void setPorts(const std::vector<u_int16_t> &ports);
		void setSSLPorts(const std::vector<u_int16_t> &ports);

	private:
		MapString _rawConfig;
		MapString _configOk;
		MapInt _configOkInt;

		void validate();
		bool isValidPath(const std::string &path) const;
		bool isValidIpAddress(const std::string &ip) const;
		bool hasRange(std::vector<std::string> const &values) const;

		// bool isPortAvailable(int port) const;
		void validatePorts();
		void validateSSLPorts();
		void validateRanges();
		std::vector<long> parseRange(const std::string &value) const;
		
		// Empecher l'assignation et l'init sans parametres
		ValidateConfig();
		ValidateConfig &operator=(const ValidateConfig &other);
};
