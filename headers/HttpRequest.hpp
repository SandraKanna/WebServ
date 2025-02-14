/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/14 09:21:05 by pdeson           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "Style.hpp"
#include "ValidateConfig.hpp"


class ClientRequest {
private:
    // Structure représentant une requête HTTP
    std::string _method;                                       // Méthode HTTP (GET, POST, etc.)
    std::string _path;                                         // Chemin de la ressource
    std::string _version;                                      // Version du protocole (ex. HTTP/1.1)
    MapString _headers; // En-têtes HTTP (clé : valeur)
    std::string _body;                                          // Corps de la requête (facultatif)
    ClientRequest();

public:
    ~ClientRequest();
    // Déclaration de la fonction de parsing
    ClientRequest(const std::string& rawRequest);
    ClientRequest(const ClientRequest &request, const ValidateConfig &Config);
    // Getters
    std::string getMethod() const { return _method; }
    std::string getPath() const { return _path; }
    std::string getVersion() const { return _version; }
    MapString getHeaders() const { return _headers; }
    std::string getBody() const { return _body; }
    // Setters
    void setMethod(const std::string& method) { _method = method; }
    void setPath(const std::string& path) { _path = path; }
    void setVersion(const std::string& version) { _version = version; }
    void setHeaders(const MapString& headers) { _headers = headers; }
    void setHeaders(const std::string& key, const std::vector<std::string>& values) { _headers[key] = values; }
    void setBody(const std::string& body) { _body = body; }
    
    // Fonction de chargement de la page d'erreur
    std::string loadErrorPage(const std::string &filePath, const std::string &errorMessage);
};