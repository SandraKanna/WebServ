/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/21 10:45:46 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "Style.hpp"
#include "ValidateConfig.hpp"

class ClientRequest {
	private:
		MapString _requestParams; 
		ValidateConfig _Config;
		ClientRequest();
		
		void parseRequest();
		void validateVersion();
		void validatePath();
		void validateAgent();
		
		// auxiliar
		void trim(std::string &str) const;
		void sendTeaPot();
		bool fileExists(const std::string &filePath) const;
		std::string normalizePath(const std::string &path) const;
	
	public:
		~ClientRequest();
		explicit ClientRequest(const std::string& rawRequest, const ValidateConfig &Config);
		MapString getRequest() const;
};