/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   server.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/15 15:05:47 by pdeson            #+#    #+#             */
/*   Updated: 2025/01/31 12:37:10 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../headers/HttpServer.hpp"
#include "../headers/HttpRequest.hpp"

// int main(int argc, char **argv)
// {
// 	if (argc != 2)
// 	{
// 		std::cerr << "Usage: " << argv[0] << " <config_file.conf>" << std::endl;
// 		return 1;
// 	}
	
// 	try
// 	{
// 		// Extraire la configuration du fichier .conf passe en parametre
// 		// configServer(argv[1]);
// 		HttpServer server(8080);
// 		server.start();
// 	}
// 	catch(const std::exception& e)
// 	{
// 		std::cerr << "Error: " << e.what() << std::endl;
// 		return 1;
// 	}
// 	return 0;
// }