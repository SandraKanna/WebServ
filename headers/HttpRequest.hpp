/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/05 11:33:29 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "Style.hpp"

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
