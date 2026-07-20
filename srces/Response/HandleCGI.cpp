#include "HttpResponse.hpp"

void HttpResponse::handleCGI(const std::string &method) {
	std::string scriptPath = _requestParams.at("Path")[0];
	if (!fileExists(scriptPath)) {
		_statusCode = 404;
		std::string content = getErrorPage(404);
		_response = createResponse(content, "text/html", "");
		return;
	}

	bool hasBody = false;
	std::string requestBody = "";
	if (method == "POST") {
		MapString::iterator it = _requestParams.find("Body");
		if (it != _requestParams.end() && !it->second.empty()) {
			hasBody = true;
			requestBody = it->second[0];
		}

	}

	_response = runCGIScript(scriptPath, method, hasBody, requestBody);
}

std::string HttpResponse::runCGIScript(const std::string &scriptPath, const std::string &method, bool hasBody, const std::string &requestBody) {
	int outPipe[2];
	std::string content;
	if (hasBody) {
		content = requestBody;
	}

	if (pipe(outPipe) == -1) {
		std::cerr << RED "pipe failed" << DEFAULT << std::endl;
		_statusCode = 500;
		content = getErrorPage(500);
		return (createResponse(content, "text/html", ""));
	}

	int inPipe[2] = { -1, -1 };
	if (hasBody) {
		if (pipe(inPipe) == -1) {
			close(outPipe[0]);
			close(outPipe[1]);
			_statusCode = 500;
			content = getErrorPage(500);
			return (createResponse(content, "text/html", ""));
		}
	}

	pid_t pid = fork();
	if (pid == -1) {
		std::cerr << RED "fork failed" << DEFAULT << std::endl;
		if (hasBody) {
			close(inPipe[0]);
			close(inPipe[1]);
		}
		close(outPipe[0]);
		close(outPipe[1]);
		_statusCode = 500;
		content = getErrorPage(500);
		return (createResponse(content, "text/html", ""));
	}

	if (pid == 0) {
		// child
		close(outPipe[0]);
		if (hasBody) {
			close(inPipe[1]);
		}
		childProcessCGI(scriptPath, method, requestBody, outPipe[1], (hasBody ? inPipe[0] : -1));
		exit(1);
	} else {
		// parent
		if (hasBody) {
			close(inPipe[0]);
		}
		close(outPipe[1]);
		return (parentProcessCGI(pid, outPipe[0], (hasBody ? inPipe[1] : -1), requestBody));
	}
}

void HttpResponse::childProcessCGI(const std::string &scriptPath, const std::string &method, const std::string &requestBody, int outPipeWrite, int inPipeRead) {
	dup2(outPipeWrite, STDOUT_FILENO);
	close(outPipeWrite);

	if (inPipeRead != -1) {
		dup2(inPipeRead, STDIN_FILENO);
		close(inPipeRead);

		std::ostringstream oss;
		oss << requestBody.size();
		setenv("CONTENT_LENGTH", oss.str().c_str(), 1);
		std::clog << YELLOW "Content-Length passed to CGI: " << requestBody.size() << DEFAULT << std::endl;
	}

	setenv("REQUEST_METHOD", method.c_str(), 1);
	MapString::iterator it = _requestParams.find("Query-String");
	if (it != _requestParams.end()) {
		setenv("QUERY_STRING", it->second[0].c_str(), 1);
		std::clog << "Query-String passed to CGI: " << it->second[0] << std::endl;
	}

	if (_requestParams.find("Content-Type") != _requestParams.end() && !_requestParams["Content-Type"].empty()) {
		setenv("CONTENT_TYPE", _requestParams["Content-Type"][0].c_str(), 1);
		std::clog << YELLOW "Content-Type passed to CGI: " << _requestParams["Content-Type"][0] << DEFAULT << std::endl;
	}

	// Verify the correct script type (Python, PHP, )
	std::string fileExtension = scriptPath.substr(scriptPath.find_last_of('.') + 1);
	std::clog << RED "scriptPath: " << scriptPath << DEFAULT << std::endl;
	if (fileExtension == "py") {
		std::clog << YELLOW "executing python script" << DEFAULT << std::endl;
		execlp("python3", "python3", scriptPath.c_str(), (char *)NULL);
	} else if (fileExtension == "php") {
		std::clog << YELLOW "executing PHP script" << DEFAULT << std::endl;
		// set environment variables for PHP CGI
		setenv("REDIRECT_STATUS", "200", 1);
		setenv("SCRIPT_FILENAME", scriptPath.c_str(), 1);
		setenv("SCRIPT_NAME", scriptPath.c_str(), 1);
		// execute the script
		execlp("php-cgi", "php-cgi", "-f", scriptPath.c_str(), (char *)NULL);
	}
	else {
		std::cerr << RED "script type not supported" << DEFAULT << std::endl;
		exit(1);
	}
	
	perror("execl failed");
	exit(1);
}

static std::string processCGIOutput(const std::string &cgiOutput) {
	std::istringstream iss(cgiOutput);
	std::string firstLine;
	if (!std::getline(iss, firstLine)) {
		return cgiOutput;
	}
	
	std::istringstream firstLineStream(firstLine);
	std::string dummy, code, message;
	firstLineStream >> dummy >> code >> message;
	std::string statusLine = "HTTP/1.1 " + code + " " + message;
	
	// fixed: split CGI headers from body so Connection: close goes INSIDE the
	// header block, not after the body (it was being rendered as page content)
	std::string headers;
	std::string body;
	std::string line;
	bool inBody = false;
	while (std::getline(iss, line)) {
		if (!inBody) {
			// strip a trailing '\r' that getline leaves
			if (!line.empty() && line[line.size() - 1] == '\r')
				line.erase(line.size() - 1);
			if (line.empty()) {   // blank line = end of CGI headers
				inBody = true;
				continue;
			}
			headers += line + "\r\n";
		} else {
			body += line + "\n";
		}
	}

	// fixed: CGI responses had no Content-Length, so the browser waited for the
	// connection to close to delimit the body — the server never closed it and
	// every CGI response stalled until the keep-alive timeout (~30s)
	bool hasContentLength = (headers.find("Content-Length:") != std::string::npos
	                      || headers.find("Content-length:") != std::string::npos);
	if (!hasContentLength) {
		std::ostringstream oss;
		oss << body.length();
		headers += "Content-Length: " + oss.str() + "\r\n";
	}

	std::string finalResponse = statusLine + "\r\n"
		+ headers
		+ "Connection: close\r\n"
		+ "\r\n"
		+ body;
	return (finalResponse);
}

std::string HttpResponse::parentProcessCGI(pid_t childPid, int outPipeRead, int inPipeWrite, const std::string &requestBody) {
	if (inPipeWrite != -1) {
		size_t totalWritten = 0;
		while (totalWritten < requestBody.size()) {
			ssize_t written = write(inPipeWrite, requestBody.c_str() + totalWritten, requestBody.size() - totalWritten);
			if (written < 0)
				break;
			totalWritten += written;
		}
		close(inPipeWrite);
	}

	std::string cgiOutput;
	std::vector<char> buffer(_Config.getInt("CGI_BUFFER_SIZE"));
 	int maxOutputSize = _Config.getInt("MAX_CGI_OUTPUT_SIZE");

	ssize_t bytesRead;
	while ((bytesRead = read(outPipeRead, buffer.data(), buffer.size())) > 0) {
		cgiOutput.append(buffer.data(), bytesRead);
		if (cgiOutput.size() > static_cast<size_t>(maxOutputSize)) {
			_statusCode = 500;
			std::string error = getErrorPage(500);
			close(outPipeRead);
			std::cerr << RED "CGI output size greater than MAX_CGI_OUTPUT_SIZE" << DEFAULT << std::endl;
			return (createResponse(error, "text/html", ""));
		}
	}
	close(outPipeRead);

	int status;
	waitpid(childPid, &status, 0);
	if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
		std::string error = getErrorPage(500);
		_statusCode = 500;
		std::cerr << RED "Child process failed" << DEFAULT << std::endl;
		return (createResponse(error, "text/html", ""));
	}
	
	std::cout << RED "cgi output: " << cgiOutput << DEFAULT << std::endl;
	
	if (cgiOutput.find("Status:") != std::string::npos) {
		std::string processedOutput = processCGIOutput(cgiOutput);
		return (processedOutput);
	}

	return (createResponse(cgiOutput, "text/html", ""));
}