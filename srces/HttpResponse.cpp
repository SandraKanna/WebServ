/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 20:50:25 by sandra            #+#    #+#             */
/*   Updated: 2025/02/12 14:22:23 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpResponse.hpp"


/*
	Examples de contenu de la Map avec les keys necessaires pour build les reponses:
	
	UPOLAD:
	{
		{"Method", {"POST"}},
		{"Path", {"/upload"}},
		{"Content-Type", {"multipart/form-data"}},
		{"filename", {"photo.png"}},
		{"file-content", {"<binary_content>"}},
		{"file-type", {"image/png"}}
	}
	{
		{"Method", {"POST"}},
		{"Path", {"/upload"}},
		{"Content-Type", {"multipart/form-data"}},
		{"filename", {"photo.png"}},
		{"file-content", {"<binary_content>"}},
		{"file-type", {"image/png"}},
		{"description", {"A beautiful sunset"}},
		{"author", {"John Doe"}}
	}

	SUBMIT:
		{"Method", {"POST"}},
		{"Path", {"/contact"}},
		{"Content-Type", {"application/x-www-form-urlencoded"}},
		{"firstname", {"John"}},
		{"email", {"john@example.com"}},
		{"message", {"Hello, I need help with my account."}}

	UPDATE RESOURCE:
	{
		{"Method", {"PUT"}},
		{"Path", {"/profile"}},
		{"Content-Type", {"application/json"}},
		{"body", {"{\"firstname\": \"John\", \"lastname\": \"Doe\", \"email\": \"john@example.com\"}"}}
	}

	DELETE:
	{
		{"Method", {"DELETE"}},
		{"Path", {"/file"}},
		{"Query-String", {"id=12345"}},  // resource a supprimer
		{"Authorization", {"Bearer <token>"}}
	}

	redirections
	https://developer.mozilla.org/en-US/docs/Web/HTTP/Status/300
*/

HttpResponse::HttpResponse(const ValidateConfig Config, const MapString& requestParams, const std::string &WebsiteDir)
	: _Config(Config)
	, _requestParams(requestParams)
	, _staticPath(WebsiteDir)
	, _statusCode(200)
	, _response("") {
	
	// std::cerr << "Debug in constructor HTTP response:\n";
	// for (MapString::const_iterator it = requestParams.begin(); it != requestParams.end(); ++it) {
	// 	std::cerr << "  " << it->first << ": ";
	// 	for (size_t i = 0; i < it->second.size(); ++i) {
	// 		std::cerr << it->second[i];
	// 		if (i != it->second.size() - 1)
	// 			std::cerr << ", ";
	// 	}
	// 	std::cerr << std::endl;
	// }
	this->handleRequest();
}

HttpResponse::~HttpResponse() {}

// ==================== BUILD THE RESPONSE ==================== //

void HttpResponse::handleRequest() {
	std::string method = _requestParams.at("Method")[0];
	// pas de switch case car on traite de strings
	if (method == "GET") {
		handleGET();
	} else if (method == "POST") {
		handlePOST();
	} else if (method == "DELETE") {
		handleDELETE();
	} else {
		_statusCode = 405;
		std::string content = getErrorPage(405);
		_response = createResponse(content, "text/html");
	}

	// } else if (method == "PUT") {
	// 	handlePUT();
}

// std::string HttpResponse::createResponse(const std::string& content, const std::string& contentType) {
// 	char length[32];
// 	sprintf(length, "%lu", content.length());
// 	// std::cerr << "Debug content type: " << contentType << std::endl;
// 	std::string headers = "HTTP/1.1 " + getStatusMessage(_statusCode) + "\r\n";
// 	headers += "Content-Type: " + contentType + "\r\n";
// 	headers += "Content-Length: ";
// 	headers += length;
// 	headers += "\r\nConnection: keep-alive\r\n\r\n";
	
// 	return (headers + content);
// }


std::string compressGzip(const std::string &str) {
	if (str.empty())
		return std::string();

	// init z_stream pour compresser/decompresser une string
	z_stream zs;
	memset(&zs, 0, sizeof(zs));
	// deflateInit2 con windowBits = 15 + 16 pour produire le format de sortie gzip
	if (deflateInit2(&zs, Z_BEST_COMPRESSION, Z_DEFLATED,
					 15 + 16, 8, Z_DEFAULT_STRATEGY) != Z_OK) {
		throw std::runtime_error("deflateInit2 failed while compressing.");
	}
	
	zs.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(str.data()));
	zs.avail_in = static_cast<uInt>(str.size());
	
	int ret;
	char outbuffer[32768];
	std::string outstring;
	
	// compresser les blocs de donnees
	do {
		zs.next_out = reinterpret_cast<Bytef*>(outbuffer);
		zs.avail_out = sizeof(outbuffer);
		
		ret = deflate(&zs, Z_FINISH);
		if (ret == Z_STREAM_ERROR) {
			deflateEnd(&zs);
			throw std::runtime_error("Zlib stream error during compression.");
		}
		
		size_t have = sizeof(outbuffer) - zs.avail_out;
		outstring.append(outbuffer, have);
	} while (ret != Z_STREAM_END);
	
	deflateEnd(&zs);
	
	if (ret != Z_STREAM_END) {
		std::ostringstream oss;
		oss << "Exception during zlib compression: (" << ret << ")";
		throw std::runtime_error(oss.str());
	}

	return (outstring);
}

std::string HttpResponse::createResponse(const std::string &content, const std::string &contentType) {
	std::string finalContent = content;
	std::string finalContentType = contentType;

	// check if compression allowed in server config
	bool enableGzip = (_Config.getString("ENABLE_GZIP") == "true");
	// check if cliente accepts compression
	std::string acceptEncoding = "";
	if (_requestParams.find("Accept-Encoding") != _requestParams.end() && !_requestParams["Accept-Encoding"].empty()) {
		acceptEncoding = _requestParams["Accept-Encoding"][0];
	}
	bool clientAcceptsGzip = (acceptEncoding.find("gzip") != std::string::npos);
	// check if content type can be compressed
	bool typeAllowed = false;
	std::vector<std::string> gzipTypes = _Config.getStringList("GZIP_TYPES");
	for (size_t i = 0; i < gzipTypes.size(); ++i) {
		// std::cerr << "Debug gzip type: " << gzipTypes[i] << std::endl;
		if (gzipTypes[i] == contentType) {
			typeAllowed = true;
			break;
		}
	}
	// compress if all checks OK
	if (enableGzip && typeAllowed && clientAcceptsGzip) {
		finalContent = compressGzip(content);
		// std::cerr << "Debug compressed content size: " << finalContent.size() << std::endl;
	}
	
	char length[32];
	sprintf(length, "%lu", finalContent.length());
	
	std::string headers = "HTTP/1.1 " + getStatusMessage(_statusCode) + "\r\n";
	headers += "Content-Type: " + finalContentType + "\r\n";
	if (enableGzip && typeAllowed && clientAcceptsGzip) {
		headers += "Content-Encoding: gzip\r\n";
		headers += "Vary: Accept-Encoding\r\n";
	}
	headers += "Content-Length: " + std::string(length) + "\r\n";
	
	std::string method = _requestParams.at("Method")[0];
	if (method == "POST")
		headers += "Connection: close\r\n\r\n";
	else
		headers += "Connection: keep-alive\r\n\r\n";
	
	return (headers + finalContent);
}

std::string HttpResponse::getResponse() const {
	return (_response);
}

// ==================== HANDLE REQUEST: GET, POST, DELETE, PUT ==================== //

void HttpResponse::handleGET() {
	std::string path = _requestParams.at("Path")[0];
	std::string fullPath = _staticPath + path;
	
	// std::cerr << "Debug1: Full Path: " << fullPath << std::endl;
	std::string content;
	 if (path == "/") {
		content = readFile(fullPath + "index.html");
		_response = createResponse(content, "text/html");
		return;
	}

	if (path.find("/errorPages/") != std::string::npos) {
		content = readFile(fullPath);
		if (content.empty()) {
			_statusCode = 404;
			content = getErrorPage(404);
		}
		_response = createResponse(content, "text/html");
		return;
	}

	if (fileExists(fullPath)) {
		content = readFile(fullPath);
		// std::cerr << "Debug2 Full Path: " << fullPath << std::endl;
		std::string contentType = tagContentType(fullPath);

		if (contentType.find("image/") != std::string::npos) {
			std::string imageHtml = "<html><body style=\"text-align:center;\">";
			imageHtml += "<img src=\"" + path + "\" alt=\"Image\">";
			imageHtml += "<br><a href=\"/index.html\">Back</a></body></html>";
		}
		_response = createResponse(content, contentType);
		_statusCode = 200;
	} else {
		_statusCode = 404;
		content = getErrorPage(404);
		_response = createResponse(content, "text/html");
	}
}

// rajouter filename dans les parametres pour pouvoir envoyer le fichier pour telechargement:
// headers += "Content-Disposition: attachment; filename=\"" + fileName + "\"\r\n";
void HttpResponse::handlePOST() {
	// a rajouter dans le parsing:
	// firstname (pour submit du html), 
	// donnees des fichiers: filename (pour upload), file-content (contenu du binaire), file-type (image.png, image/jpeg, etc)
	// multipart/form-data pour la transmission de donnees (fichiers)
	std::string content;
	if (_requestParams.find("firstname") != _requestParams.end() && !_requestParams["firstname"].empty()) {
		std::string name = _requestParams["firstname"][0];
		content = "<html><head><link rel=\"stylesheet\" href=\"/style.css\"></head><body>";
		content += "<h1>Hello " + name + "</h1>";
		content += "<div class=\"back-button\"><a href=\"/index.html\">Back</a></div>";
		content += "</body></html>";
		_statusCode = 200;
	} else {
		content = getErrorPage(500);
		content += "<a href=\"/index.html\">Back</a>";
		content += "</body></html>";
		_statusCode = 500;
	}
	_response = createResponse(content, "text/html");
	// headers += "\r\nConnection: close\r\n\r\n"; --> a rajouter dans la reponse pour le request POST

}

void HttpResponse::handlePUT() {
	// a rajouter dans le parsing:
	// dans les headers: Cookies et Authorization pour savoir si le client a le droit de mettre a jour des resources

	_statusCode = 418;
	std::string content = getErrorPage(418);
	_response = createResponse(content, "text/html");
}

void HttpResponse::handleDELETE() {
	// a rajouter dans le parsing:
	// Query Strings (/resource?id=123) pour pouvoir acceder a la resource demandee
	// dans les headers: Cookies et Authorization pour savoir si le client peut delete des resources	
   _statusCode = 401;
   std::string content = getErrorPage(401);
   _response = createResponse(content, "text/html");


}

// ==================== ERROR RESPONSE HANDLING ==================== //

std::string HttpResponse::getErrorPage(int statusCode) const {
	std::string content;
	switch (statusCode) {
		case 401:
			content = readFile(_staticPath + _Config.getStringList("ERROR_PAGES_401_1")[1]);
			if (content.empty()) {
				content = "<html><body><h1>401 Authentication required</h1></body></html>";
			}
			break;
		case 404:
			content = readFile(_staticPath + _Config.getStringList("ERROR_PAGES_404")[1]);
			// std::cerr << "Debug page 404 path: " << _Config.getStringList("ERROR_PAGES_404")[1] << std::endl;
			if (content.empty()) {
				content = "<html><body><h1>404 Not Found</h1></body></html>";
			}
			break;
		case 405:
			content = readFile(_staticPath + _Config.getStringList("ERROR_PAGES_405")[1]);
			if (content.empty()) {
				content = "<html><body><h1>405 Method Not Allowed</h1></body></html>";
			}
			break;
		case 418:
			content = readFile(_staticPath + _Config.getStringList("ERROR_PAGES_418_1")[1]);
			if (content.empty()) {
				content = "<html><body><h1>418 I'm a Teapot!</h1></body></html>";
			}
			break;
		case 500:
			content = readFile(_staticPath + _Config.getStringList("ERROR_PAGES_500")[1]);
			if (content.empty()) {
				content = "<html><body><h1>500 Internal Server Error</h1></body></html>";
			}
			break;
		default:
			content = readFile(_staticPath + _Config.getStringList("ERROR_PAGES_418_2")[1]);
			// std::cerr << "Debug default page path: " << _Config.getStringList("ERROR_PAGES_404")[1] << std::endl;
			if (content.empty()) {
				content = "<html><body><h1>418 Would you like a cup of tea?</h1></body></html>";
			}
			// content = "<html><body><h1>Unknown Error</h1></body></html>";
	}
	return (content);
}

// ==================== HELPERS ==================== //

std::string HttpResponse::tagContentType(const std::string &fullPath) {
	// Tag Content-Type based on extension name for static content
		std::string extension = fullPath.substr(fullPath.find_last_of('.') + 1);
		std::string contentType;

		if (extension == "html" || extension == "htm") {
			contentType = "text/html";
		} else if (extension == "css") {
			contentType = "text/css";
		} else if (extension == "js") {
			contentType = "application/javascript";
		} else if (extension == "jpg" || extension == "jpeg") {
			contentType = "image/jpeg";
		} else if (extension == "png") {
			contentType = "image/png";
		} else if (extension == "gif") {
			contentType = "image/gif";
		} else if (extension == "bmp") {
			contentType = "image/bmp";
		} else if (extension == "ico") {
			contentType = "image/x-icon";
		} else if (extension == "pdf") {
			contentType = "application/pdf";
		} else {
			contentType = "application/octet-stream";  // Default for binary files
		}
	return (contentType);
}

bool HttpResponse::fileExists(const std::string &filePath) const {
	std::ifstream file(filePath.c_str());
	return file.good();
}

std::string HttpResponse::readFile(const std::string &filePath) const {
    std::ifstream file(filePath.c_str(), std::ios::binary);  // always open in binary mode
    std::string content;
    if (file.is_open()) {
        std::stringstream buffer;
        buffer << file.rdbuf();
        content = buffer.str();
        file.close();
    }
    return content;
}

std::string HttpResponse::getStatusMessage(int statusCode) const {
	switch (statusCode) {
		case 200: return "200 OK";
		case 404: return "404 Not Found";
		case 500: return "500 Internal Server Error";
		case 405: return "405 Method Not Allowed";
		case 401: return "401 Unauthorized";
		case 418: return "418 I'm a Teapot";
		default: return "Unknown Status";
	}
}
