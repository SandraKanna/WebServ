/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   BuildResponse.cpp                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: skanna <skanna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/02/27 20:43:15 by sandra            #+#    #+#             */
/*   Updated: 2025/03/03 12:20:36 by skanna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpResponse.hpp"

// ==================== MAIN METHOD TO BUILD THE FINAL RESPONSE ==================== //

std::string HttpResponse::createResponse(const std::string &content, const std::string &contentType, const std::string &filename = "") {
	// check if redirection
	if (_statusCode == 301) {
		std::string location = _requestParams.at("Location")[0];
				
		// fixed: safe lookup — .at()[0] threw std::out_of_range on requests without Host header, killing the whole server
		MapString::const_iterator hostIt = _requestParams.find("Host");
		std::string host = "";
		if (hostIt != _requestParams.end() && !hostIt->second.empty()) {
			host = hostIt->second[0];
		}

		// use http protocol and host to avoid abiguous interpretations by the browser
		std::string absoluteLocation = "http://" + host + location;
		
		std::string headers = "HTTP/1.1 301 Moved Permanently\r\n";
		headers += "Location: " + absoluteLocation + "\r\n";
		headers += "Content-Length: 0\r\n";
		headers += "Connection: close\r\n\r\n";
		return headers;
	}
	
	// prepare headers
	std::string finalContent = "";
	std::string headers = "HTTP/1.1 " + getStatusMessage(_statusCode) + "\r\n";
	headers += "Content-Type: " + contentType + "\r\n";

	// Check if client accepts compression
	bool isBinaryFile = false;
	std::string acceptEncoding = "";
	if (_requestParams.find("Accept-Encoding") != _requestParams.end() && !_requestParams["Accept-Encoding"].empty()) {
		acceptEncoding = _requestParams["Accept-Encoding"][0];
		finalContent = handleCompression(acceptEncoding, contentType, content, isBinaryFile);
	}
	if (!finalContent.empty()) {
		headers += "Content-Encoding: gzip\r\n";
		headers += "Vary: Accept-Encoding\r\n";
	}
	else {
		finalContent = content;
	}

	// If it's an image or binary file and filename is provided, force download
	if (isBinaryFile && !filename.empty()) {
		headers += "Content-Disposition: attachment; filename=\"" + filename + "\"\r\n";
		std::clog << YELLOW "WARNING: binary file will be downloaded or uploaded." DEFAULT << std::endl;
	}

	// always add the content length to avoid misreadings
	// fix: use std::ostringstream instead of sprintf — this file already uses
	// ostringstream elsewhere, no reason to reach for a C string function here
	std::ostringstream lengthStream;
	lengthStream << finalContent.length();
	headers += "Content-Length: " + lengthStream.str() + "\r\n";
	
	// for anything else than GET, close connection after sending the response
	if (_requestParams.at("Method")[0] == "GET") {
		headers += "Connection: keep-alive\r\n\r\n";
	} else {
   		headers += "Connection: close\r\n\r\n";
	}

	return (headers + finalContent);
}

// ==================== GZIP COMPRESSION ==================== //

static std::string compressGzip(const std::string &str) {
	if (str.empty())
		return std::string();

	// init z_stream pour compresser/decompresser une string
	z_stream zs;
	memset(&zs, 0, sizeof(zs));
	// deflateInit2 with windowBits = 15 + 16 to produce a gzip output format
	if (deflateInit2(&zs, Z_BEST_COMPRESSION, Z_DEFLATED,
					 15 + 16, 8, Z_DEFAULT_STRATEGY) != Z_OK) {
		throw std::runtime_error("deflateInit2 failed while compressing.");
	}
	
	zs.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(str.data()));
	zs.avail_in = static_cast<uInt>(str.size());
	
	int ret;
	char outbuffer[32768]; // 32KB standard buffer size for compression
	std::string outstring;
	
	// compress data up to outbuffer size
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

std::string HttpResponse::handleCompression(std::string acceptEncoding, std::string const & contentType, std::string const &content, bool &isBinary) {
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

	// Check if compression is allowed in the server config
	bool enableGzip = (_Config.getString("ENABLE_GZIP") == "true");
	
	// No compress images or binary files
	isBinary = (contentType.find("image/") != std::string::npos ||
						 contentType.find("video/") != std::string::npos ||
						 contentType.find("audio/") != std::string::npos ||
						 contentType.find("application/octet-stream") != std::string::npos);
	if (enableGzip && typeAllowed && clientAcceptsGzip && !isBinary) {
		std::clog << GREEN "files successfully compressed with Gzip!" DEFAULT << std::endl;		
		return(compressGzip(content));
	}
	return("");
}

// ==================== DIRECTORY LISTING ==================== //

std::string HttpResponse::generateListPage(const std::string& mediaDir) {
	std::ostringstream html;

	// fixed: return an HTML fragment — this content is appended to upload.html,
	// emitting a second full document produced nested <html> and a duplicated navbar html
	html << "<div class=\"container\">"
     << "<h1>Media Files</h1><ul>";

	// fixed: create the media directory on first use instead of failing —
	// git does not track empty directories, so a fresh clone lacks medias/
	// and the previous code returned a 500 on a perfectly healthy server
	struct stat st;
	if (stat(mediaDir.c_str(), &st) != 0) {
		if (mkdir(mediaDir.c_str(), 0755) != 0) {
			_statusCode = 500;
			std::cerr << "Unable to create media directory: " << mediaDir << std::endl;
			return getErrorPage(_statusCode);
		}
	}

	DIR* dir = opendir(mediaDir.c_str());
	struct dirent* ent;
	bool hasFiles = false;
	if (dir != NULL) {
		while ((ent = readdir(dir)) != NULL) {
			if (ent->d_type == DT_REG && ent->d_name[0] != '.') { // fixed: skip hidden files (.gitkeep, .DS_Store)			
				hasFiles = true;
				html << "<li>" << ent->d_name
					 << " <button onclick=\"deleteFile('" << ent->d_name << "')\">Delete</button></li>";
			}
		}
		closedir(dir);
		
		if (!hasFiles) {
			// fixed: removed bogus 204 — we do return a body, so this stays a 200
			std::clog << YELLOW "Media folder opened but no files uploaded yet" DEFAULT << std::endl;
			html << "<li>No media uploaded yet.</li>";
		}
	} 
	else {
		_statusCode = 500;
		std::cerr << "Unable to open media directory: " << mediaDir << std::endl;
		return getErrorPage(_statusCode);
	}
	
	// Reponse in JavaScript : fetch() allows to delete a ressource and show the result without reloading the page
	html << "</ul><script>function deleteFile(filename) {\n"
			<< "  const encodedFilename = encodeURIComponent(filename);\n"
			<< "  const url = '/medias/' + encodedFilename;\n"
			<< "  console.log('Deleting:', url);\n"
			<< "  fetch(url, { method: 'DELETE' })\n"
			<< "    .then(response => response.json())\n"
			<< "    .then(data => {\n"
			<< "      if (data.error) { alert(data.error); } else { location.reload(); }\n"
			<< "    })\n"
			<< "    .catch(error => alert('Error: ' + error));\n"
			<< "}</script></div>";
	
	std::clog << GREEN "Directory listing content successfully created" DEFAULT << std::endl;
	return (html.str());
}
