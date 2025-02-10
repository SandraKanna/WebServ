#include "HttpServer.hpp"
#include "LoadConfig.hpp"
#include "ValidateConfig.hpp"
#include "HttpResponse.hpp"

int main(int argc, char **argv) {
	if (argc != 2) {
		std::cerr << "Usage: " << argv[0] << " <config_file.conf>" << std::endl;
		return (1);
	}
	try {
		// read config file and load raw data
		LoadConfig loader(argv[1]);
		std::map<std::string, std::vector<std::string> > rawConfig = loader.load();
		// parse, validate and convert config data to the correct types
		ValidateConfig config(rawConfig);
		
		
		//
		std::string filePath = config.getString("ERROR_LOG");
		std::string dirPath = filePath.substr(0, filePath.find_last_of("/"));

		if (access(dirPath.c_str(), F_OK) == -1) {
			std::cout << "Le repertoire '" << dirPath << "' n'existe pas. Creation en cours..." << std::endl;
			if (mkdir(dirPath.c_str(), 0755) == 0) {
				std::cout << "Repertoire cree avec succes" << dirPath << std::endl;
			} else {
				std::cerr << "Erreur lors de la creation du repertoire" << std::endl;
				return 1;
			}
		}

		if (access(filePath.c_str(), F_OK) == -1) {
			std::ofstream file(filePath.c_str());
			if (file) {
				std::cout << "Fichier cree avec succes" << filePath << std::endl;
			} else {
				std::cerr << "Erreur lors de la creation du fichier" << std::endl;
			}
		} else {
			std::cout << "Le fichier existe deja" << std::endl;
		}
		//


		// run the server and start browsing the DreamTeam42 website
		HttpServer server(config);
		server.start();
	}
	catch (const std::exception &e) {

		std::ofstream logFile("home/jpeter/Desktop/WebServ/LogFiles/error.log", std::ios::app);
		if (logFile) {
			logFile << "Error: " << e.what() << std::endl;
		} else {
			std::cerr << "Impossible d'écrire dans le fichier de log !" << std::endl;
		}
		return (1);
	}

	return (0);
}
