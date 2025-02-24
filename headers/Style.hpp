/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Style.hpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 11:22:38 by skanna            #+#    #+#             */
/*   Updated: 2025/02/24 21:03:19 by sandra           ###   ########.fr       */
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
#include <cstring>
#include<dirent.h> // manage directory entries
#include <signal.h> // signal
#include <ctime> // time
#include <dirent.h>

//errors
#include <stdexcept>
#include <cerrno>

//containers
#include <vector>
#include <map>
#include <queue>
#include <set>

//system and network
#include <fcntl.h> // to monitor open fds properties like O_NONBLOCK, mode non bloquant
#include <sys/socket.h>
#include <sys/epoll.h>
#include <netinet/in.h>
#include <sys/select.h> // FD_SETSIZE
#include <sys/stat.h> // to check if path exists
#include <unistd.h> // for socket(AF_INET, SOCK_STREAM, 0);
#include <sys/types.h>
#include <sys/wait.h>

// certificates ssl
#include <openssl/ssl.h>
#include <openssl/err.h>

// data compression
#include <zlib.h> //deflateInit

// ------------------- Alias & macros ------------------- //
typedef std::map<std::string, std::vector<std::string> > MapString;
typedef std::map<std::string, std::vector<int> > MapInt;

// ------------------- Définition des couleurs ------------------- //
# define DEFAULT "\033[39m"
# define BLACK "\033[30m"
# define GREY "\033[90m"
# define RED "\033[31m"
# define CYAN "\033[36m"
# define GREEN "\033[32m"
# define YELLOW "\033[33m"
# define BLUE "\033[94m"
# define MAGENTA "\033[35m"
