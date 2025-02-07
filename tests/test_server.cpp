/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   test_server.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:05:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/02/07 11:08:48 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <iostream>
#include <vector>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string>

class TestClient {
private:
    int _socket;
    std::string _response;

public:
    TestClient() : _socket(-1) {}
    
    bool connect(const char* host, int port) {
        _socket = socket(AF_INET, SOCK_STREAM, 0);
        if (_socket < 0) return false;
        
        struct sockaddr_in addr;
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        addr.sin_addr.s_addr = inet_addr(host);
        
        return ::connect(_socket, (struct sockaddr*)&addr, sizeof(addr)) >= 0;
    }
    
    bool send_request() {
        std::string request = "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n";
        return send(_socket, request.c_str(), request.length(), 0) > 0;
    }
    
    bool receive_response() {
        char buffer[1024];
        int bytes = recv(_socket, buffer, sizeof(buffer) - 1, 0);
        if (bytes > 0) {
            buffer[bytes] = '\0';
            _response.append(buffer);
            return true;
        }
        return false;
    }
    
    void close_connection() {
        if (_socket != -1) {
            close(_socket);
            _socket = -1;
        }
    }
    
    const std::string& get_response() const { return _response; }
};

int main() {
    const int NUM_CLIENTS = 1002;
    std::vector<TestClient> clients(NUM_CLIENTS);
    
    // Test 1: Connexions simultanées
    std::cout << "Test 1: Connexions simultanées..." << std::endl;
    for (int i = 0; i < NUM_CLIENTS; ++i) {
        if (!clients[i].connect("127.0.0.1", 8080)) {
            std::cout << "Échec de la connexion pour le client " << i << std::endl;
            return 1;
        }
    }
    
    // Test 2: Envoi simultané de requêtes
    std::cout << "Test 2: Envoi de requêtes..." << std::endl;
    for (int i = 0; i < NUM_CLIENTS; ++i) {
        if (!clients[i].send_request()) {
            std::cout << "Échec de l'envoi pour le client " << i << std::endl;
            return 1;
        }
    }
    
    // Test 3: Réception des réponses
    std::cout << "Test 3: Réception des réponses..." << std::endl;
    for (int i = 0; i < NUM_CLIENTS; ++i) {
        if (!clients[i].receive_response()) {
            std::cout << "Échec de la réception pour le client " << i << std::endl;
            return 1;
        }
        std::cout << "Client " << i << " a reçu une réponse" << std::endl;
    }
    
    // Nettoyage
    for (int i = 0; i < NUM_CLIENTS; ++i) {
        clients[i].close_connection();
    }
    
    std::cout << "Tests terminés avec succès!" << std::endl;
    return 0;
}