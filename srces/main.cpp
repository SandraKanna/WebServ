#include "HttpServer.hpp"
#include "LoadConfig.hpp"
#include "ValidateConfig.hpp"

int main(int argc, char **argv) {
	if (argc != 2) {
		std::cerr << "Usage: " << argv[0] << " <config_file.conf>" << std::endl;
		return (1);
	}

	try {
		// raw config
		LoadConfig loader(argv[1]);
		std::map<std::string, std::vector<std::string> > rawConfig = loader.load();
		// std::cerr << "\n--------------- Raw Configuration Data ----------------\n" << std::endl;
		// for (std::map<std::string, std::vector<std::string> >::const_iterator it = rawConfig.begin();
		//      it != rawConfig.end(); ++it) {
		//     std::cout << "Key: " << it->first << " -> ";
		//     for (size_t i = 0; i < it->second.size(); ++i)
		//         std::cout << it->second[i] << " ";
		//     std::cout << std::endl;
		// }

		std::cerr << "\n--------------- Configuration Data loaded ----------------\n" << std::endl;
		ValidateConfig config(rawConfig);
		config.validate();
		const std::map<std::string, std::vector<std::string> >& conf = config.getConfig();
		for (std::map<std::string, std::vector<std::string> >::const_iterator it = conf.begin();
			 it != conf.end(); ++it) {
			std::cout << "Key: " << it->first << " -> ";
			for (size_t i = 0; i < it->second.size(); ++i)
				std::cout << it->second[i] << " ";
			std::cout << std::endl;
		}

		std::cerr << "\n--------------- checking ports list ----------------\n" << std::endl;
		std::vector<u_int16_t> ports = config.getPorts();
		std::cout << "Loaded Ports from config: ";
		for (size_t i = 0; i < ports.size(); ++i)
			std::cout << ports[i] << " ";
		std::cout << std::endl;

		std::string docRoot = config.getString("DOCUMENT_ROOT");
		int maxCon = config.getInt("MAX_CONNECTIONS");
		std::cout << "DOCUMENT_ROOT: " << docRoot << std::endl;
		std::cout << "MAX_CONNECTIONS: " << maxCon << std::endl;

		HttpServer server(config);
		server.start();
	}
	catch (const std::exception &e) {
		std::cerr << "Error: " << e.what() << std::endl;
		return (1);
	}

	return (0);
}
