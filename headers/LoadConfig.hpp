/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   LoadConfig.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/04 21:08:33 by sandra            #+#    #+#             */
/*   Updated: 2025/02/04 23:01:50 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once
#include <string>
#include <map>
#include <vector>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cctype>

class LoadConfig {
public:
	explicit LoadConfig(const std::string &filename);
	~LoadConfig();

	std::map<std::string, std::vector<std::string> > load() const;

private:
	std::string _filename;
	void trim(std::string &str) const;
};
