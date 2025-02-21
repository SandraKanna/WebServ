/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerCache.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:01:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/19 15:36:52 by pdeson           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "Style.hpp"

struct CacheEntry {
    std::vector<char> content; // Contenu du fichier
    time_t timestamp; // Date de dernière modification
};

class ServerCache
{
public:
    ServerCache(size_t maxSize, time_t expirationTime);
    ~ServerCache();
    
    bool getCache(const std::string &path, std::vector<char> &data);
    void storeCache(const std::string &path, const std::vector<char> &data);
    std::string readFile(const std::string &filePath);
    
private:
    std::map<std::string, CacheEntry> _cache;
    const size_t _maxSize; // Taille maximale du cache en nombre de fichiers
    const time_t _expirationTime; // Durée de vie maximale d'un fichier dans le cache
    const bool _enabled;

    ServerCache();
};