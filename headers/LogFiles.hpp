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

#pragma once

#include "ValidateConfig.hpp"
#include "Style.hpp"

class LogFiles {
    public:
        LogFiles(const ValidateConfig &config);
        LogFiles(const LogFiles &other);
        ~LogFiles();

        std::string getDirPath() const { return (this->DirPath); }
        std::string getAccessFilePath() const { return (this->AccessFilePath); }
        std::string getErrorFilePath() const { return (this->ErrorFilePath); }

        void printCurrentDateTime(std::ofstream &logFile);
        void createLogFiles();

    private:
        std::string DirPath;
        std::string AccessFilePath;
        std::string ErrorFilePath;
        std::ofstream AccessFile;
        std::ofstream ErrorFile;

        LogFiles &operator=(const LogFiles &other);
};