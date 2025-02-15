#include "HttpServer.hpp"
#include "LoadConfig.hpp"
#include "ValidateConfig.hpp"
#include "HttpResponse.hpp"

HttpServer* server_ptr = NULL;

void handle_signal(int signal) {
	// Penser a fermer les dup2 des fichiers de logs
	if ((signal == SIGINT || signal == SIGQUIT) && server_ptr) {
		server_ptr->stop();
	}
}

int main(int argc, char **argv) {
	if (argc != 2) {
		std::cerr << RED << "Usage: " << argv[0] << " <config_file.conf>" << DEFAULT << std::endl;
		return (1);
	}
	
	try {
		// read config file and load raw data
		LoadConfig loader(argv[1]);
		std::map<std::string, std::vector<std::string> > rawConfig = loader.load();
		// parse, validate and convert config data to the correct types
		ValidateConfig config(rawConfig);
		std::clog << "\n--------------- Configuration Data validated ----------------\n" << std::endl;
		const std::map<std::string, std::vector<std::string> >& conf = config.getConfig();
		for (std::map<std::string, std::vector<std::string> >::const_iterator it = conf.begin();
			 it != conf.end(); ++it) {
			std::cout << "Key: " << it->first << " -> ";
			for (size_t i = 0; i < it->second.size(); ++i)
				std::cout << it->second[i] << " ";
			std::cout << std::endl;
		}

		std::clog << "\n--------------- Configuration INT data ----------------\n" << std::endl;
		const std::map<std::string, std::vector<int> >& confint = config.getConfigInt();
		for (std::map<std::string, std::vector<int> >::const_iterator it = confint.begin();
			it != confint.end(); ++it) {
			std::cout << "Key: " << it->first << " -> ";
			for (size_t i = 0; i < it->second.size(); ++i)
				std::cout << it->second[i] << " ";
			std::cout << std::endl;
		}

		std::cerr <<  "Debug bool DIR LIST: " << config.getBool("ENABLE_DIRECTORY_LISTING") << std::endl;
		std::cerr <<  "Debug bool SSL: " << config.getBool("ENABLE_SSL") << std::endl;

		// run the server and start browsing the DreamTeam42 website
		HttpServer server(config);
		server_ptr = &server;
		signal(SIGINT, handle_signal);
		signal(SIGQUIT, handle_signal);
		server.start();
	}
	catch (const std::exception &e) {
		std::cerr << RED << "Error: " << e.what() << DEFAULT << std::endl;
		return (1);
	}

	return (0);
}
