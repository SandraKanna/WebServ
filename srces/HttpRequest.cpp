/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/14 10:15:44 by pdeson           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../headers/HttpRequest.hpp"

ClientRequest::ClientRequest(const std::string& rawRequest) {
    // ClientRequest request;
    std::istringstream stream(rawRequest);
    std::string line;

    // Parse la ligne de requête (méthode, chemin, version)
    if (std::getline(stream, line)) {
        std::istringstream lineStream(line);
        lineStream >> _method >> _path >> _version;
    }

    // Parse les en-têtes
    while (std::getline(stream, line) && line != "\r") {
        size_t delimiterPos = line.find(":");
        if (delimiterPos != std::string::npos) {
            std::string key = line.substr(0, delimiterPos);
            std::string value = line.substr(delimiterPos + 1);
            // Nettoie les espaces inutiles
            if (!key.empty() && !value.empty()) {
                key.erase(key.find_last_not_of(" \r\n\t") + 1);
                value.erase(0, value.find_first_not_of(" \r\n\t"));
                value.erase(value.find_last_not_of(" \r\n\t") + 1);
                std::vector<std::string> tokens;
                std::stringstream ss(value);
                std::string token;
                while (std::getline(ss, token, ','))
                    tokens.push_back(token);
                
                _headers[key] = tokens;
            }
        }
    }
    // Parse le corps (s'il existe)
    std::string body;
    while (std::getline(stream, line)) {
        body += line + "\n";
    }
    if (!body.empty())
        _body = body.substr(0, body.length() - 1); // Supprime le dernier '\n'
}

ClientRequest::~ClientRequest() {
    return;
}

ClientRequest::ClientRequest(const ClientRequest &request, const ValidateConfig &Config) {
    // Définition des méthodes, chemins et versions HTTP valides
    const std::vector<std::string> validMethods = Config.getStringList("ALLOWED_METHODS");
    
    const std::string validPathArray[] = {"/", "/medias", "/images"};
    const std::vector<std::string> validPaths(validPathArray, validPathArray + sizeof(validPathArray) / sizeof(validPathArray[0]));
    
    const std::string validVersionsArray[] = {"HTTP/1.0", "HTTP/1.1", "HTTP/2.0"};
    const std::vector<std::string> validVersions(validVersionsArray, validVersionsArray + sizeof(validVersionsArray) / sizeof(validVersionsArray[0]));
    
    bool isValid = true;
    std::string errorMessage;
    std::string errorPagePath;

    // Valider la méthode HTTP
    bool methodValid = false;
    for (size_t i = 0; i < validMethods.size(); ++i) {
        if (validMethods[i] == request._method) {
            methodValid = true;
            break;
        }
    }
    if (methodValid) {
        _method = request._method;
    } else {
        _method = "GET";
        isValid = false;
        errorMessage = "Invalid HTTP method: " + request._method;
        errorPagePath = "errorPages/error405.html"; // Page d'erreur pour méthode non autorisée
        std::cerr << RED << errorMessage << DEFAULT << std::endl;
    }

    // // Valider le chemin
    // bool pathValid = false;
    // for (size_t i = 0; i < validPaths.size(); ++i) {
    //     if (validPaths[i] == request._path) {
    //         pathValid = true;
    //         break;
    //     }
    // }
    // if (pathValid) {
        _path = request._path;
    // } else {
    //     _path = "/errorPages";
    //     isValid = false;
    //     errorMessage = "Invalid path: " + request._path;
    //     errorPagePath = "errorPages/error404.html"; // Page d'erreur pour chemin non trouvé
    //     std::cerr << RED << errorMessage << DEFAULT << std::endl;
    // }

    // Valider la version HTTP
    bool versionValid = false;
    for (size_t i = 0; i < validVersions.size(); ++i) {
        if (validVersions[i] == request._version) {
            versionValid = true;
            break;
        }
    }
    if (versionValid) {
        _version = request._version;
    } else {
        _version = "HTTP/1.1";
        isValid = false;
        errorMessage = "Invalid HTTP version: " + request._version;
        errorPagePath = "errorPages/error500.html"; // Page d'erreur pour version HTTP non supportée
        std::cerr << RED << errorMessage << DEFAULT << std::endl;
    }

    // Copier les en-têtes et le corps
    _headers = request._headers;
    _body = request._body;

    // Modifier la requête si le serveur doit retourner une page d'erreur
    if (!isValid) {
        _headers.clear();
        std::vector<std::string> errorHeaders;
        errorHeaders.push_back("text/html");
        setHeaders("Content-Type", errorHeaders);
        _body = loadErrorPage(errorPagePath, errorMessage);
    }
}

std::string ClientRequest::loadErrorPage(const std::string &filePath, const std::string &errorMessage) {
    std::ifstream file(filePath.c_str());
    if (!file.is_open()) {
        return "<html><body><h1>Error</h1><p>" + errorMessage + "</p></body></html>";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}
