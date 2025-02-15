/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ValidateConfig.hpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jpeter <jpeter@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/15 10:12:12 by jpeter            #+#    #+#             */
/*   Updated: 2025/02/15 12:04:13 by jpeter           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "LogFiles.hpp"

LogFiles::LogFiles(const ValidateConfig &config) {
    this->AccessFilePath = config.getString("ACCESS_LOG");
    this->ErrorFilePath = config.getString("ERROR_LOG");
    this->DirPath = this->AccessFilePath.substr(0, this->AccessFilePath.find_last_of("/"));

    // creation of LogFiles folder
    if (access(this->DirPath.c_str(), F_OK) == -1)
        mkdir(this->DirPath.c_str(), 0755);

    this->AccessFile.open(this->AccessFilePath.c_str(), std::ios::app);
    this->ErrorFile.open(this->ErrorFilePath.c_str(), std::ios::app);

    createLogFiles();
}

LogFiles::LogFiles(const LogFiles &other) {
    *this = other;
}

LogFiles::~LogFiles() {
    std::cout.rdbuf(NULL);
    std::cerr.rdbuf(NULL);
}

void LogFiles::printCurrentDateTime(std::ofstream &logFile) {
    std::time_t now = std::time(NULL);
    std::tm* localTime = std::localtime(&now);

    logFile << std::endl << "	" << (localTime->tm_mday < 10 ? "0" : "") << localTime->tm_mday << "/"
            << (localTime->tm_mon + 1 < 10 ? "0" : "") << (localTime->tm_mon + 1) << "/"
            << (localTime->tm_year + 1900) << " "
            << (localTime->tm_hour < 10 ? "0" : "") << localTime->tm_hour << ":"
            << (localTime->tm_min < 10 ? "0" : "") << localTime->tm_min << ":"
            << (localTime->tm_sec < 10 ? "0" : "") << localTime->tm_sec
            << std::endl;
}

void LogFiles::createLogFiles() {

    // creation of access.log file and do redirection of std::cout to it
    LogFiles::printCurrentDateTime(this->AccessFile);
    std::cout.rdbuf(this->AccessFile.rdbuf());
    
    // creation of error.log file and do redirection of std::cerr to it
    LogFiles::printCurrentDateTime(this->ErrorFile);
    std::cerr.rdbuf(this->ErrorFile.rdbuf());
}

LogFiles &LogFiles::operator=(const LogFiles &other) {
    this->DirPath = other.DirPath;
    this->AccessFilePath = other.AccessFilePath;
    this->ErrorFilePath = other.ErrorFilePath;
    return (*this);
}