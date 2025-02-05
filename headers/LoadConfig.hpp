/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   LoadConfig.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/04 21:08:33 by sandra            #+#    #+#             */
/*   Updated: 2025/02/05 15:30:42 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once
#include "Style.hpp"

class LoadConfig {
	public:
		explicit LoadConfig(const std::string &filename);
		~LoadConfig();

		std::map<std::string, std::vector<std::string> > load() const;

	private:
		std::string _filename;
		void trim(std::string &str) const;
		
		// Empecher la copie et l'init sans parametres
		LoadConfig();
		LoadConfig(const LoadConfig &other);
		LoadConfig &operator=(const LoadConfig &other);
};
