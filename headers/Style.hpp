/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Style.hpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 11:22:38 by skanna            #+#    #+#             */
/*   Updated: 2025/02/05 15:10:43 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

//basic libraries to manage strings and streams
#include <iostream>
#include <string>
#include <cstring>
#include <sstream>
#include <fstream>
#include <cstdlib>
#include <limits> // std::numeric_limits

//C libraries --> attention, prioriser les librairies C++
#include <cctype>
// #include <stdio.h> 
#include <unistd.h>

//errors
#include <stdexcept>
#include <cerrno>

//containers
#include <vector>
#include <map>
#include <queue>

//system and network
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <netinet/in.h>
#include <sys/select.h> // FD_SETSIZE
#include <sys/stat.h> // to check if path exists

// ------------------- Alias & macros ------------------- //
typedef std::map<std::string, std::vector<std::string> > MapString;
typedef std::map<std::string, std::vector<int> > MapInt;
