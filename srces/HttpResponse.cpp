/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sandra <sandra@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/05 20:50:25 by sandra            #+#    #+#             */
/*   Updated: 2025/02/23 01:52:03 by sandra           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpResponse.hpp"

HttpResponse::HttpResponse(const ValidateConfig Config, const MapString& requestParams, ServerCache &cache, int status)
	: _Config(Config)
	, _requestParams(requestParams)
	, _statusCode(status)
	, _response("")
	, _cache(cache) {
	
	_staticPath = _Config.getString("DOCUMENT_ROOT");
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
		std::string content = getErrorPage(_statusCode);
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
	char outbuffer[32768]; // 32KB standard buffer size for compression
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

std::string HttpResponse::generateListPage(const std::string& mediaDir) {
	std::string html = "<html><body><h1>Media Files</h1><ul>";
	DIR* dir;
	struct dirent* ent;
	bool hasFiles = false;
	// _statusCode = 302;
	if ((dir = opendir(mediaDir.c_str())) != NULL) {
		std::cerr << "DEBUG: Is a directory" << std::endl;
		while ((ent = readdir(dir)) != NULL) {
			if (ent->d_type == DT_REG) {
				hasFiles = true;
				html += "<li>" + std::string(ent->d_name) +
					" <button onclick=\"deleteFile('" + std::string(ent->d_name) + "')\">Delete</button></li>";
			}
		}
		closedir(dir);
	} else {
		_statusCode = 500;
		std::cerr << RED "Unable to open media directory: " << mediaDir << DEFAULT << std::endl;
		return(getErrorPage(_statusCode));
	}

	if (!hasFiles) {
		_statusCode = 204;
		std::clog << YELLOW "Media folder opened but no files uploaded yet" << DEFAULT << std::endl;
		html += "<li>No media uploaded yet.</li>";
	}
	// Reponse in JavaScript : fetch() allows to delete a ressource and show the result without reloading the page
	html += "</ul><script>function deleteFile(filename) {\n";
	html += "  const encodedFilename = encodeURIComponent(filename);\n";
	html += "  const url = '/medias/' + encodedFilename;\n";
	html += "  console.log('Deleting:', url);\n";
	html += "  fetch(url, { method: 'DELETE' })\n";
	html += "    .then(response => response.json())\n";
	html += "    .then(data => {\n";
	html += "      if (data.error) { alert(data.error); } else { location.reload(); }\n";
	html += "    })\n";
	html += "    .catch(error => alert('Error: ' + error));\n";
	html += "}</script></body></html>";

	std::clog << GREEN "Directory listing content successfully created" DEFAULT << std::endl;
	return html;
}

std::string HttpResponse::createResponse(const std::string &content, const std::string &contentType, const std::string &filename = "") {
    // check if redirection
	if (_statusCode == 301) {
        std::string location = _requestParams.at("Path")[0];
		if (location.substr(0, 2) != "./") {
			location = "." + location;
		}
	
		std::clog << RED "Debug: new location with './': " << location << DEFAULT << std::endl;
	
		std::clog << RED "Debug: new location: " << location << DEFAULT << std::endl;
        std::string headers = "HTTP/1.1 " + getStatusMessage(_statusCode) + "\r\n";
        headers += "Location: " + location + "\r\n";
        headers += "Content-Length: 0\r\n";
        headers += "Connection: close\r\n\r\n";
        return (headers);
    }
	
	std::string finalContent = content;
    std::string finalContentType = contentType;

    // Check if compression is allowed in the server config
    bool enableGzip = (_Config.getString("ENABLE_GZIP") == "true");
	std::cerr <<  "...creating response..." << std::endl;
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
	// std::cerr <<  "...passed compressing part.." << std::endl;
    char length[32];
    sprintf(length, "%lu", finalContent.length());
	
    std::string headers = "HTTP/1.1 " + getStatusMessage(_statusCode) + "\r\n";
	std::clog << BLUE "Header  for response: " << headers << DEFAULT << std::endl;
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
	
	if (_requestParams.at("Method")[0] == "GET") {
		headers += "Connection: keep-alive\r\n\r\n";
	} else {
   		headers += "Connection: close\r\n\r\n";
	}

    return (headers + finalContent);
}

// ==================== HANDLE REQUEST: GET, POST, DELETE, PUT ==================== //

void HttpResponse::handleGET() {
	std::string path = _requestParams.at("Path")[0];
	if (isCGI(path)) {
        handleCGI("GET");
        return;
    }
	std::clog << BLUE "DEBUG current status in GET: " << _statusCode << " |  path: " << path << DEFAULT << std::endl;
	std::string content;
	if (path == "/medias") {
	// if (_statusCode == 302) {
		if (!_Config.isBool("ENABLE_DIRECTORY_LISTING")) {
			_statusCode = 403;
			std::clog << RED "Forbidden. Directory listing not enabled." << DEFAULT << std::endl;
			content = getErrorPage(_statusCode);
			_response = createResponse(content, "text/html", "");
		}
		else {
			std::clog << BLUE "calling listing with status : " << _statusCode << DEFAULT << std::endl;
			// content = generateListPage(_staticPath + _Config.getString("MEDIA_DIR"));
			std::cerr << YELLOW "DEBUG: generating list from: " << _staticPath + "/medias/" << DEFAULT << std::endl;
			content = generateListPage(_staticPath + "/medias");
			std::cerr << YELLOW "DEBUG: creating response for listing"  << DEFAULT << std::endl;
			_response = createResponse(content, "text/html", "");
		}
		return;
	}
	
	if (fileExists(path)) {
		// _statusCode = 200;
		content = _cache.readFile(path);
		std::string contentType = tagContentType(path);
		std::string filename = path.substr(path.find_last_of('/') + 1);
		
		if (contentType.find("image/") != std::string::npos) {
			_response = createResponse(content, contentType, filename); 
		}
		else {
			_response = createResponse(content, contentType, "");
		}
		
		return;
	}
	_statusCode = 404;
	content = getErrorPage(_statusCode);
	_response = createResponse(content, "text/html", "");
}

void HttpResponse::handlePOST() {
	std::string path = _requestParams.at("Path")[0];
	if (isCGI(path)) {
        handleCGI("POST");
        return;
    }
	// else: check si le client a l'autorisation pour uploader (login page)
	_statusCode = 405;
	std::string content = getErrorPage(_statusCode);	
	_response = createResponse(content, "text/html", "");
}

void HttpResponse::handleDELETE() {
	// dans les headers: Cookies et Authorization pour savoir si le client peut delete des resources	

	std::string path = _requestParams.at("Path")[0];
	// std::string mediaDir = _Config.getString("MEDIA_DIR");
	std::string content;
	std::clog << BLUE "DELETE path: " << path << DEFAULT << std::endl;
	if (path.find("medias") == std::string::npos) {
		std::clog << RED "is not /medias/ folder: " << path << DEFAULT << std::endl;
		_statusCode = 403;
		content = getErrorPage(_statusCode);
		_response = createResponse(content, "text/html", "");
		return;
	}

	if (fileExists(path)) {
		if (std::remove(path.c_str()) == 0) {
			_statusCode = 200;
			content = "{\"message\": \"File deleted successfully.\"}";
			_response = createResponse(content, "application/json", "");
		} else {
			_statusCode = 500;
			content = getErrorPage(_statusCode);
			_response = createResponse(content, "text/html", "");
		}
	} else {
		_statusCode = 404;
		content = getErrorPage(_statusCode);
		_response = createResponse(content, "text/html", "");
	}
}

// ==================== ERROR RESPONSE HANDLING ==================== //

std::string HttpResponse::getErrorPage(int statusCode) const {
	std::string content;
	switch (statusCode) {
		case 401:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_401_1"));
			if (content.empty()) {
				content = "<html><body><h1>401 Authentication required</h1></body></html>";
			}
			break;
		case 403:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_403"));
			if (content.empty()) {
				content = "<html><body><h1>403 Forbidden access</h1></body></html>";
			}
			break;
		case 404:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_404"));
			if (content.empty()) {
				content = "<html><body><h1>404 Not Found</h1></body></html>";
			}
			break;
		case 405:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_405"));
			if (content.empty()) {
				content = "<html><body><h1>405 Method Not Allowed</h1></body></html>";
			}
			break;
		case 418:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_418_1"));
			if (content.empty()) {
				content = "<html><body><h1>418 I'm a Teapot!</h1></body></html>";
			}
			break;
		case 500:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_500"));
			if (content.empty()) {
				content = "<html><body><h1>500 Internal Server Error</h1></body></html>";
			}
			break;
		default:
			content = _cache.readFile(_staticPath + _Config.getString("ERROR_PAGES_418_2"));
			if (content.empty()) {
				std::cerr << RED "DEBUG: unkwon error" << DEFAULT << std::endl;
				content = "<html><body><h1>418 Would you like a cup of tea?</h1></body></html>";
			}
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
	std::ifstream file(filePath.c_str(), std::ios::binary); //always open in binary mode
	return (file.good());
}

std::string HttpResponse::getStatusMessage(int statusCode) const {
	switch (statusCode) {
		// case 200: return "200 OK";
		case 301: return "301 Moved permanently";
		case 302: return "302 Moved temporarily";
		case 401: return "401 Unauthorized";
		case 403: return "403 Forbidden";
		case 404: return "404 Not Found";
		case 405: return "405 Method Not Allowed";
		case 418: return "418 I'm a Teapot";
		case 500: return "500 Internal Server Error";
		default: return "200 OK";
	}
}

bool HttpResponse::isCGI(const std::string &path) {
	std::string cgi = _Config.getString("CGI_BIN");
	if (path.find(cgi) != std::string::npos) {
		return (true);
	}
	return (false);
}
