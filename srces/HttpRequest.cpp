/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/12 11:51:25 by pdeson           ###   ########.fr       */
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

//     // Liste des méthodes HTTP valides
// const std::set<std::string> validMethods = {"GET", "POST", "DELETE"};

// // Vérifier si la version HTTP est valide
// bool isValidHttpVersion(const std::string& version) {
//     return version == "HTTP/1.0" || version == "HTTP/1.1" || version == "HTTP/2.0";
// }

// // Vérifier si le chemin est valide (exemple basique)
// bool isValidPath(const std::string& path) {
//     return !path.empty() && path[0] == '/';
// }

// // Vérifier si l'exécution d'un script est demandée
// bool isScriptExecution(const std::string& path) {
//     return path == "/script.py";
// }

ClientRequest::ClientRequest(const ClientRequest &request) {
    // if (validMethods.find(request._method) == validMethods.end()) {
    //     throw std::invalid_argument("Methode HTTP invalide: " + request._method);
    // }
    // if (!isValidPath(request._path) && !isScriptExecution(request._path)) {
    //     throw std::invalid_argument("Chemin invalide: " + request._path);
    // }
    // if (!isValidHttpVersion(request._version)) {
    //     throw std::invalid_argument("Version HTTP invalide: " + request._version);
    // }
    
    _method = request._method;
    _path = request._path;
    _version = request._version;
    _headers = request._headers;
    _body = request._body;
    
}
