#include "HttpServer.hpp"
#include "LoadConfig.hpp"
#include "ValidateConfig.hpp"
#include "HttpResponse.hpp"
#include <ctime>

void printCurrentDateTime(std::ofstream &logFile) {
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

int main(int argc, char **argv) {
	if (argc != 2) {
		std::cerr << "Usage: " << argv[0] << " <config_file.conf>" << std::endl;
		return (1);
	}
	std::string filePath;
	try {
		// read config file and load raw data
		LoadConfig loader(argv[1]);
		std::map<std::string, std::vector<std::string> > rawConfig = loader.load();
		// parse, validate and convert config data to the correct types
		ValidateConfig config(rawConfig);
		
		
		//
		filePath = config.getString("ACCESS_LOG");
		std::string dirPath = filePath.substr(0, filePath.find_last_of("/"));
		
		if (access(dirPath.c_str(), F_OK) == -1)
		mkdir(dirPath.c_str(), 0755);
		
		if (access(filePath.c_str(), F_OK) == -1)
			std::ofstream file(filePath.c_str());
		
		std::ofstream file(filePath.c_str(), std::ios::app);
		printCurrentDateTime(file);
		std::cerr.rdbuf(file.rdbuf());
		
		filePath = config.getString("ERROR_LOG");
		if (access(filePath.c_str(), F_OK) == -1)
			std::ofstream file(filePath.c_str());
		//


		// run the server and start browsing the DreamTeam42 website
		HttpServer server(config);
		server.start();
	}
	catch (const std::exception &e) {

		std::ofstream logFile(filePath.c_str(), std::ios::app);
		if (logFile) {
			printCurrentDateTime(logFile);
			logFile << "Error: " << e.what() << std::endl;
		}
		return (1);
	}

	return (0);
}
