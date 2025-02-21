#include "HttpServer.hpp"
#include "LoadConfig.hpp"
#include "ValidateConfig.hpp"
#include "HttpResponse.hpp"
#include "LogFiles.hpp"

HttpServer* server_ptr = NULL;
LogFiles* logFiles_ptr = NULL;

void handle_signal(int signal) {
	if ((signal == SIGINT || signal == SIGQUIT) && server_ptr) {
		if (logFiles_ptr) {
			delete logFiles_ptr;
			logFiles_ptr = NULL;
		}
		if (server_ptr)
			server_ptr->stop();
	}
}

int main(int argc, char **argv) {
	if (argc != 2) {
		std::cout << RED << "Usage: " << argv[0] << " <config_file.conf>" << DEFAULT << std::endl;
		return (1);
	}
	
	try {
		// read config file and load raw data
		LoadConfig loader(argv[1]);
		std::map<std::string, std::vector<std::string> > rawConfig = loader.load();

		// parse, validate and convert config data to the correct types
		ValidateConfig config(rawConfig);

		// Create the LogFiles object
		if (config.isBool("LOG_FILES")) {
			std::cout << GREEN << "Log files enabled" << DEFAULT << std::endl;
			logFiles_ptr = new LogFiles(config);
		}
		else
			std::cout << YELLOW << "Log files disabled" << DEFAULT << std::endl;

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
	if (logFiles_ptr) {
		delete logFiles_ptr;
		logFiles_ptr = NULL;
	}
	return (0);
}
