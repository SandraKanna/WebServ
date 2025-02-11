/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Style.hpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 11:22:38 by skanna            #+#    #+#             */
/*   Updated: 2025/02/07 19:02:58 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

//basic libraries to manage strings and streams
#include <iostream>
#include <string>
#include <cstring>
#include <sstream>
#include <fstream>
#include <limits> // std::numeric_limits
#include <algorithm>  // std::min std::max

//C friendly libraries
#include <cstdio> // sprintf
#include <cctype>
#include <cstdlib>
// #include <stdio.h> ?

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
#include <unistd.h> // for socket(AF_INET, SOCK_STREAM, 0);

// ------------------- Alias & macros ------------------- //
typedef std::map<std::string, std::vector<std::string> > MapString;
typedef std::map<std::string, std::vector<int> > MapInt;

// ------------------- Lists ------------------- //
enum HttpMethod {
    HTTP_GET,
    HTTP_POST,
    HTTP_PUT,
    HTTP_DELETE,
    HTTP_UNKNOWN
};
