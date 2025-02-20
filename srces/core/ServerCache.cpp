/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerCache.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: Invalid date        by                   #+#    #+#             */
/*   Updated: 2025/02/19 16:26:14 by pdeson           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ServerCache.hpp"

ServerCache::ServerCache(size_t maxSize, time_t expirationTime) \
    : _maxSize(maxSize), _expirationTime(expirationTime), _enabled(maxSize > 0) {}
    
bool ServerCache::getCache(const std::string &path, std::vector<char> &data) {
    if (!_enabled) return false;
    
    
    std::map<std::string, CacheEntry>::iterator it = _cache.find(path);
    if (it != _cache.end()) {
        // Verifie si le cache a dépassé MAX_AGE
        time_t now = std::time(0);
        if (difftime(now, it->second.timestamp) <= _expirationTime) {
            data = it->second.content;
            std::cerr << BLUE << "ServerCache::getCache" << DEFAULT << std::endl;
            return true;
        } else {
            _cache.erase(it); // Supprime le cache expiré
        }
    }
    return false;
}
    
void ServerCache::storeCache(const std::string &path, const std::vector<char> &data) {
    if (!_enabled) return;

    std::cerr << BLUE << "ServerCache::storeCache" << DEFAULT << std::endl;
    // Vérifie si le cache est plein
    if (_cache.size() >= _maxSize) {
        std::cerr << YELLOW << "Cache is full, removing the oldest entry" << DEFAULT << std::endl;
        _cache.erase(_cache.begin()); // Supprime le premier élément
    }
    CacheEntry entry;
    entry.content = data;
    entry.timestamp = std::time(0); // Heure actuelle
    _cache[path] = entry;
}

std::string ServerCache::readFile(const std::string &filePath) {
    std::vector<char> fileData;
    
    // Vérifie si le cache est activé et fonctionnel
    if (_enabled && getCache(filePath, fileData)) {
        std::string ret(fileData.begin(), fileData.end());
        return ret;
    }
    // Lire le fichier depuis le disque
    std::ifstream file(filePath.c_str(), std::ios::binary);
    if (file) {
        fileData.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
        if (_enabled)
            storeCache(filePath, fileData); // Stocke le fichier en cache
        std::string ret(fileData.begin(), fileData.end());
        return ret;
    }
    return "";
}

ServerCache::~ServerCache() {
    _cache.clear();
}
