/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   LoadConfig.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/04 21:10:05 by sandra            #+#    #+#             */
/*   Updated: 2025/02/04 21:12:00 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "LoadConfig.hpp"

LoadConfig::LoadConfig(const std::string &filename) : _filename(filename) {}

LoadConfig::~LoadConfig() {}

void LoadConfig::trim(std::string &str) const {
	// handle comments "//"
	size_t commentPos = str.find("//");
	if (commentPos != std::string::npos)
		str = str.substr(0, commentPos);
	
	// handle quotes
	size_t pos = 0;
	while ((pos = str.find('"', pos)) != std::string::npos)
		str.erase(pos, 1);

	// handle whites spaces
	size_t start = str.find_first_not_of(" \t");
	if (start == std::string::npos) {
		str = "";
		return;
	}
	size_t end = str.find_last_not_of(" \t");
	str = str.substr(start, end - start + 1);
}

std::map<std::string, std::vector<std::string> > LoadConfig::load() const {
	std::map<std::string, std::vector<std::string> > configMap;
	std::ifstream file(_filename.c_str());
	if (!file.is_open())
		throw std::runtime_error("No se pudo abrir el archivo de configuración: " + _filename);
	
	std::string line;
	while (std::getline(file, line)) {
		trim(line);
		if (line.empty() || line[0] == '#' || line[0] == ';')
			continue;
		
		size_t equalsPos = line.find('=');
		if (equalsPos == std::string::npos)
			throw std::runtime_error("Línea inválida en configuración: " + line);
		
		std::string key = line.substr(0, equalsPos);
		std::string value = line.substr(equalsPos + 1);
		trim(key);
		trim(value);
		// trim ';' at the end if it exists
		if (!value.empty() && value[value.size() - 1] == ';')
			value.erase(value.size() - 1);

		// handle lists
		if (value.size() >= 2 && value[0] == '{' && value[value.size() - 1] == '}') {
			// Se quitan las llaves.
			value = value.substr(1, value.size() - 2);
			std::istringstream iss(value);
			std::string token;
			std::vector<std::string> values;
			while (std::getline(iss, token, ',')) {
				trim(token);
				if (!token.empty())
					values.push_back(token);
			}
			configMap[key] = values;
		} else {
			// handle single
			configMap[key].push_back(value);
		}
	}
	return (configMap);
}
