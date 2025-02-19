/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/19 11:51:49 by skanna           ###   ########.fr       */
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
		void validateVersion() const;
		void validatePath();
		void validateAgent();
		
		// auxiliar
		void trim(std::string &str) const;
		std::string loadErrorPage(const std::string &filePath, const std::string &errorMessage);
		bool fileExists(const std::string &filePath) const;
		
	public:
		~ClientRequest();
		explicit ClientRequest(const std::string& rawRequest, const ValidateConfig &Config);
		MapString getRequest() const;
};