/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 20:50:25 by sandra            #+#    #+#             */
/*   Updated: 2025/02/13 18:03:18 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpResponse.hpp"

HttpResponse::HttpResponse(const ValidateConfig Config, const MapString& requestParams, const std::string &WebsiteDir)
	: _Config(Config)
	, _requestParams(requestParams)
	, _staticPath(WebsiteDir)
	, _statusCode(200)
	, _response("") {
	
	std::cerr << "Debug in constructor HTTP response:\n";
	for (MapString::const_iterator it = requestParams.begin(); it != requestParams.end(); ++it) {
		std::cerr << "  " << it->first << ": ";
		for (size_t i = 0; i < it->second.size(); ++i) {
			std::cerr << it->second[i];
			if (i != it->second.size() - 1)
				std::cerr << ", ";
		}
		std::cerr << std::endl;
	}
	this->handleRequest();
}

HttpResponse::~HttpResponse() {}

// ==================== GETTER ==================== //

std::string HttpResponse::getResponse() const {
	return (_response);
}

// ==================== BUILD THE RESPONSE ==================== //

void HttpResponse::handleRequest() {
	std::string method = _requestParams.at("Method")[0];
	if (method == "GET") {
		handleGET();
	} else if (method == "POST") {
		handlePOST();
	} else if (method == "DELETE") {
		handleDELETE();
	} else {
		_statusCode = 405;
		std::string content = getErrorPage(405);
		_response = createResponse(content, "text/html", "");
	}
}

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

std::string HttpResponse::createResponse(const std::string &content, const std::string &contentType, const std::string &filename = "") {
    std::string finalContent = content;
    std::string finalContentType = contentType;

    // Check if compression is allowed in the server config
    bool enableGzip = (_Config.getString("ENABLE_GZIP") == "true");

    // Check if client accepts compression
    std::string acceptEncoding = "";
    if (_requestParams.find("Accept-Encoding") != _requestParams.end() && !_requestParams["Accept-Encoding"].empty()) {
        acceptEncoding = _requestParams["Accept-Encoding"][0];
    }
    bool clientAcceptsGzip = (acceptEncoding.find("gzip") != std::string::npos);

    // Check if content type can be compressed
    bool typeAllowed = false;
    std::vector<std::string> gzipTypes = _Config.getStringList("GZIP_TYPES");
    for (size_t i = 0; i < gzipTypes.size(); ++i) {
        if (gzipTypes[i] == contentType) {
            typeAllowed = true;
            break;
        }
    }

    // No compress images or binary files
    bool isBinaryFile = (contentType.find("image/") != std::string::npos ||
                         contentType.find("video/") != std::string::npos ||
                         contentType.find("audio/") != std::string::npos ||
                         contentType.find("application/octet-stream") != std::string::npos);

    if (enableGzip && typeAllowed && clientAcceptsGzip && !isBinaryFile) {
        finalContent = compressGzip(content);
    }

    char length[32];
    sprintf(length, "%lu", finalContent.length());

    std::string headers = "HTTP/1.1 " + getStatusMessage(_statusCode) + "\r\n";
    headers += "Content-Type: " + finalContentType + "\r\n";

    // If it's an image or binary file and filename is provided, force download
    if (isBinaryFile && !filename.empty()) {
        headers += "Content-Disposition: attachment; filename=\"" + filename + "\"\r\n";
    }

    if (enableGzip && typeAllowed && clientAcceptsGzip && !isBinaryFile) {
        headers += "Content-Encoding: gzip\r\n";
        headers += "Vary: Accept-Encoding\r\n";
    }

    headers += "Content-Length: " + std::string(length) + "\r\n";
    headers += "Connection: keep-alive\r\n\r\n";

    return (headers + finalContent);
}

// ==================== HANDLE REQUEST: GET, POST, DELETE, PUT ==================== //

void HttpResponse::handleGET() {
	std::string path = _requestParams.at("Path")[0];
	std::string fullPath = _staticPath + path;
	
	std::cerr << "Debug in GET for " << fullPath << std::endl;
	if (isCGI(path)) {
        handleCGI("GET");
        return;
    }
	// std::cerr << "Debug1: Full Path: " << fullPath << std::endl;
	std::string content;
	 if (path == "/") {
		content = readFile(fullPath + "index.html");
		_response = createResponse(content, "text/html", "");
		return;
	}

	if (path.find("/errorPages/") != std::string::npos) {
		content = readFile(fullPath);
		if (content.empty()) {
			_statusCode = 404;
			content = getErrorPage(404);
		}
		_response = createResponse(content, "text/html", "");
		return;
	}

	if (fileExists(fullPath)) {
		content = readFile(fullPath);
		// std::cerr << "Debug2 Full Path: " << fullPath << std::endl;
		std::string contentType = tagContentType(fullPath);
		std::string filename = fullPath.substr(fullPath.find_last_of('/') + 1);
		
		if (contentType.find("image/") != std::string::npos) {
			// std::string imageHtml = "Content-Disposition: attachment; filename=\"" + filename + "\"\r\n";
			// _response = createResponse(imageHtml, "text/html");
			_response = createResponse(content, contentType, filename); 
		}
		else {
			_response = createResponse(content, contentType, "");
		}
		_statusCode = 200;
		return;
	}
	_statusCode = 404;
	content = getErrorPage(404);
	_response = createResponse(content, "text/html", "");
}


void HttpResponse::handlePOST() {
	std::string path = _requestParams.at("Path")[0];
	// std::cerr << "Debug in POST for " << path << std::endl;
	if (isCGI(path)) {
        handleCGI("POST");
        return;
    }
	std::string content;
	content = getErrorPage(500);
	content += "<a href=\"/index.html\">Back</a>";
	content += "</body></html>";
	_statusCode = 500;
	_response = createResponse(content, "text/html", "");
}

void HttpResponse::handlePUT() {
	// dans les headers: Cookies et Authorization pour savoir si le client a le droit de mettre a jour des resources

	_statusCode = 418;
	std::string content = getErrorPage(418);
	_response = createResponse(content, "text/html", "");
}

void HttpResponse::handleDELETE() {
	// dans les headers: Cookies et Authorization pour savoir si le client peut delete des resources	
   _statusCode = 401;
   std::string content = getErrorPage(401);
   _response = createResponse(content, "text/html", "");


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

bool HttpResponse::isCGI(const std::string &path) {
    return (path.find("/cgi-bin/") == 0);
}

