/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Style.hpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 11:22:38 by skanna            #+#    #+#             */
/*   Updated: 2025/02/12 08:35:11 by pdeson           ###   ########.fr       */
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
#include <signal.h> // signal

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
