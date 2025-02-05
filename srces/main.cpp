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
		ValidateConfig config(rawConfig);
		// std::cerr << "\n--------------- Configuration Data validated ----------------\n" << std::endl;
		// const std::map<std::string, std::vector<std::string> >& conf = config.getConfig();
		// for (std::map<std::string, std::vector<std::string> >::const_iterator it = conf.begin();
		// 	 it != conf.end(); ++it) {
		// 	std::cout << "Key: " << it->first << " -> ";
		// 	for (size_t i = 0; i < it->second.size(); ++i)
		// 		std::cout << it->second[i] << " ";
		// 	std::cout << std::endl;
		// }

		HttpServer server(config);
		server.start();
	}
	catch (const std::exception &e) {
		std::cerr << "Error: " << e.what() << std::endl;
		return (1);
	}

	return (0);
}
