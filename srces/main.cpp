#include "HttpServer.hpp"
#include "LoadConfig.hpp"
#include "ValidateConfig.hpp"
#include "HttpResponse.hpp"

HttpServer* server_ptr = NULL;

void handle_signal(int signal) {
	if (signal == SIGINT && server_ptr)
		server_ptr->stop();
}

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
		std::clog << "\n--------------- Configuration Data validated ----------------\n" << std::endl;
		const std::map<std::string, std::vector<std::string> >& conf = config.getConfig();
		for (std::map<std::string, std::vector<std::string> >::const_iterator it = conf.begin();
			 it != conf.end(); ++it) {
			std::cout << "Key: " << it->first << " -> ";
			for (size_t i = 0; i < it->second.size(); ++i)
				std::cout << it->second[i] << " ";
			std::cout << std::endl;
		}
		// run the server and start browsing the DreamTeam42 website
		HttpServer server(config);
		server_ptr = &server;
		signal(SIGINT, handle_signal);
		server.start();
	}
	catch (const std::exception &e) {
		std::cerr << "Error: " << e.what() << std::endl;
		return (1);
	}

	return (0);
}
