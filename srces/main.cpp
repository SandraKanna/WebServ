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

		// run the server and start browsing the DreamTeam42 website
		HttpServer server(config);
		server_ptr = &server;
		signal(SIGINT, handle_signal);
		signal(SIGQUIT, handle_signal);
		signal(SIGPIPE, SIG_IGN);
		server.start();
	}
	catch (const std::exception &e) {
		std::cerr << RED << "Error: " << e.what() << DEFAULT << std::endl;
		return (1);
	}

	return (0);
}
