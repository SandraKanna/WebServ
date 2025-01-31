#include "HttpServer.hpp"
#include "ServerConfig.hpp"

int main(int argc, char **argv) {
	if (argc != 2) {
		std::cerr << "Usage: " << argv[0] << " <config_file.conf>" << std::endl;
		return (1);
	}

	try {
		// load the config
		ServerConfig config(argv[1]);
		config.parse();

		std::cerr << "\n--------------- Configuration Data loaded ----------------\n" << std::endl;
		std::map<std::string, ConfigValue*> configData = config.getConfig();
		for (std::map<std::string, ConfigValue*>::iterator it = configData.begin(); it != configData.end(); ++it) {
			std::cout << "Key: " << it->first << " -> ";
			it->second->print();
		}

		std::cerr << "\n--------------- checking ports list ----------------\n" << std::endl;
		std::vector<u_int16_t> ports = config.getPorts();
		if (ports.empty()) {
            std::cerr << "Error: No ports available in the configuration!" << std::endl;
            return (1);
        }
		//for debug
		std::cerr << "Loaded Ports from config: ";
		for (size_t i = 0; i < ports.size(); ++i) {
			std::cerr << ports[i] << " ";
		}
		std::cerr << std::endl;
		// Init server in the first port of the list
		HttpServer server(ports[0]);
		server.start();
	}
	catch (const std::exception &e) {
		std::cerr << "Error: " << e.what() << std::endl;
		return (1);
	}

	return (0);
}
