/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/12 15:47:25 by pdeson           ###   ########.fr       */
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
    (void)Config;
    _method = request._method;
    _path = request._path;
    _version = request._version;
    _headers = request._headers;
    _body = request._body;
    
}

// ClientRequest::ClientRequest(const ClientRequest &request, const ValidateConfig &Config) {
//     // Definition des méthodes, chemins et versions HTTP valides
//     const std::vector<std::string> validMethods = Config.getStringList("ALLOWED_METHODS");
    
//     const std::string validPathArray[] = {"/", "/files", "/profile", "/contact", "/images", "/upload"};
//     const std::vector<std::string> validPaths(validPathArray, validPathArray + sizeof(validPathArray) / sizeof(validPathArray[0]));
    
//     const std::string validVersionsArray[] = {"HTTP/1.0", "HTTP/1.1", "HTTP/2.0"};
//     const std::vector<std::string> validVersions(validVersionsArray, validVersionsArray + sizeof(validVersionsArray) / sizeof(validVersionsArray[0]));
    
//     // const std::vector<std::string> HeaderGzip = Config.getStringList("VALID_HEADERS");
    
//     for (size_t i = 0; i < validMethods.size(); ++i) {
//         if (validMethods[i] == request._method) {
//             setMethod(request._method);
//             break;
//         }
//     }
//     if (getMethod().empty()) {
//         setMethod("GET");
//         std::cerr << BLUE << "Requete invalide: " + getMethod() << DEFAULT << std::endl;
//     }
//     for (size_t i = 0; i < validPaths.size(); ++i) {
//         if (validPaths[i] == request._path) {
//             setPath(request._path);
//             std::cerr << "Chemin Requete: " + getPath() << std::endl;
//             break;
//         }
//     }
//     if (getPath().empty())
//         setPath("/errorPages");
//     std::cerr << BLUE << "Chemin modifie: " + getPath() << DEFAULT << std::endl;
    
//     for (size_t i = 0; i < validVersions.size(); ++i) {
//         std::cerr << "Version Requete: " + request._version << std::endl;
//         if (validVersions[i] == request._version) {
//             std::cerr << "Version [i]: " + validVersions[i] << std::endl; 
//             setVersion(request._version);
//             break;
//         }
//     }
//     if (getVersion().empty()) {
//         setVersion("HTTP/1.1");
//         std::cerr << BLUE << "Version HTTP invalide: " + getVersion() << DEFAULT << std::endl;
//     }
        
//     _headers = request._headers;
//     _body = request._body;
    
// }
