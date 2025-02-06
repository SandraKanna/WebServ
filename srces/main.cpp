#include "HttpServer.hpp"
#include "LoadConfig.hpp"
#include "ValidateConfig.hpp"
#include "HttpResponse.hpp"

// int main(int argc, char **argv) {
// 	if (argc != 2) {
// 		std::cerr << "Usage: " << argv[0] << " <config_file.conf>" << std::endl;
// 		return (1);
// 	}
	
// 	try {
// 		// raw config
// 		LoadConfig loader(argv[1]);
// 		std::map<std::string, std::vector<std::string> > rawConfig = loader.load();
// 		ValidateConfig config(rawConfig);

// 		HttpServer server(config);
// 		server.start();
// 		MapString requestParams = {
// 			{"Method", {"GET"}},
// 			{"Path", {"/favicon.ico"}}
// 		};
// 		HttpResponse response(requestParams);
//         response.buildResponse();

//         std::cout << "Response:\n" << response.getResponse() << std::endl;
// 	}
// 	catch (const std::exception &e) {
// 		std::cerr << "Error: " << e.what() << std::endl;
// 		return (1);
// 	}

// 	return (0);
// }
