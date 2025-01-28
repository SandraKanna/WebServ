/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpServer.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/01/24 11:32:06 by pdeson           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include <string>
#include <map>
#include <sstream>
#include <iostream>

// Structure représentant une requête HTTP
struct HttpRequest {
    std::string method;                        // Méthode HTTP (GET, POST, etc.)
    std::string path;                          // Chemin de la ressource
    std::string version;                       // Version du protocole (ex. HTTP/1.1)
    std::map<std::string, std::string> headers; // En-têtes HTTP (clé : valeur)
    std::string body;                          // Corps de la requête (facultatif)
};

// Déclaration de la fonction de parsing
HttpRequest parseHttpRequest(const std::string& rawRequest);
