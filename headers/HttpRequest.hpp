/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/21 12:31:38 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "Style.hpp"
#include "ValidateConfig.hpp"

class ClientRequest {
	private:
		MapString _requestParams; 
		ValidateConfig _Config;
		int	_status;
		ClientRequest();
		
		void parseRequest();
		void validateVersion();
		void validatePath();
		void validateAgent();
		
		// auxiliar
		void trim(std::string &str) const;
		bool fileExists(const std::string &filePath) const;
		std::string normalizePath(const std::string &path);
	
	public:
		~ClientRequest();
		explicit ClientRequest(const std::string& rawRequest, const ValidateConfig &Config);
		MapString getRequest() const;
		int getStatus() const;
};