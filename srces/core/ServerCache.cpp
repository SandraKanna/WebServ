/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpServer.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: Invalid date        by                   #+#    #+#             */
/*   Updated: 2025/02/17 16:59:28 by pdeson           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ServerCache.hpp"

ServerCache::ServerCache(size_t maxSize, time_t expirationTime) \
    : _maxSize(maxSize), _expirationTime(expirationTime) {}
    
bool ServerCache::getCache(const std::string &path, std::vector<char> &data) {
    std::map<std::string, CacheEntry>::iterator it = _cache.find(path);
    if (it != _cache.end()) {
        // Verifie si le cache a dépassé MAX_AGE
        time_t now = std::time(0);
        if (difftime(now, it->second.timestamp) <= _expirationTime) {
            data = it->second.content;
            return true;
        } else {
            _cache.erase(it); // Supprime le cache expiré
        }
    }
    return false;
}
    
void ServerCache::storeCache(const std::string &path, const std::vector<char> &data) {
    // Vérifie si le cache est plein
    if (_cache.size() >= _maxSize) {
        _cache.erase(_cache.begin()); // Supprime le premier élément
    }
    CacheEntry entry;
    entry.content = data;
    entry.timestamp = std::time(0); // Heure actuelle
    _cache[path] = entry;
}

ServerCache::~ServerCache() {
    _cache.clear();
}
