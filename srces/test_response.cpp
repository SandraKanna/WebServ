#include "HttpResponse.hpp"
#include "Style.hpp"

// void testHttpResponse(const std::string &method, const std::string &path, const std::string &websiteDir) {
// 	MapString requestParams;

// 	// exemples de requette
// 	requestParams["Method"].push_back(method);
// 	requestParams["Path"].push_back(path);
// 	requestParams["Version"].push_back("HTTP/1.1");
// 	requestParams["Host"].push_back("localhost:8080");

// 	HttpResponse response(requestParams, websiteDir);
// 	std::cout << "Response for " << method << " request to " << path << ":\n";
// 	std::cout << response.getResponse() << std::endl;
// }

// int main() {
// 	std::string websiteDir = "./siteWebCss";

// 	std::cout << "\n--- Test GET ---\n";
// 	testHttpResponse("GET", "/index.html", websiteDir);
// 	testHttpResponse("GET", "/index.html", websiteDir);

// 	std::cout << "\n--- Test POST ---\n";
// 	testHttpResponse("POST", "/form.html", websiteDir);

// 	std::cout << "\n--- Test PUT ---\n";
// 	testHttpResponse("PUT", "/team.html", websiteDir);

// 	std::cout << "\n--- Test DELETE ---\n";
// 	testHttpResponse("DELETE", "/upload.html", websiteDir);

// 	return 0;
// }
