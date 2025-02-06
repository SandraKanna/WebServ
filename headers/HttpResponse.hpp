/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 16:31:36 by skanna            #+#    #+#             */
/*   Updated: 2025/02/06 00:50:57 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "Style.hpp"

class HttpResponse {
public:
    explicit HttpResponse(const MapString& requestParams, const std::string& WebsiteDir);
    
    void buildResponse();
    std::string getResponse() const;

private:
    MapString _requestParams;  // Parámetros de la solicitud HTTP
    std::string _staticPath;
	int _statusCode;           // Código de estado HTTP (200, 404, etc.)
    std::string _response;     // Respuesta completa (cabecera + cuerpo)

    // Methods to handle 4 types of responses
    void handleGET();
    void handlePOST();
    void handlePUT();
    void handleDELETE();

	// build full response:
	std::string createResponse(const std::string& message);
   
    // helpers
    std::string getErrorPage(int statusCode) const;
	std::string getStatusMessage(int statusCode) const;
	bool fileExists(const std::string &filePath) const;
	std::string readFile(const std::string &filePath) const;
	
};


