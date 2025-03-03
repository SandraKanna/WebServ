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
		if (inPipeRead != -1)
			write(STDIN_FILENO, requestBody.c_str(), requestBody.size());
		close(inPipeRead);
	}

	std::vector<std::string> envVars;
	
	envVars.push_back("REQUEST_METHOD=" + method);
	envVars.push_back("SCRIPT_FILENAME=" + scriptPath);
	envVars.push_back("SCRIPT_NAME=" + scriptPath);
	envVars.push_back("REDIRECT_STATUS=200");

	MapString::iterator it = _requestParams.find("Content-Length");
	if (it != _requestParams.end()) {
		envVars.push_back("CONTENT_LENGTH=" + it->second[0]);
	} else {
		std::ostringstream oss;
		oss << requestBody.size();
		envVars.push_back("CONTENT_LENGTH=" + oss.str());
	}

	it = _requestParams.find("Content-Type");
	if (it != _requestParams.end() && !it->second.empty()) {
		envVars.push_back("CONTENT_TYPE=" + it->second[0]);
	}

	it = _requestParams.find("Query-String");
	if (it != _requestParams.end()) {
		envVars.push_back("QUERY_STRING=" + it->second[0]);
	}

	std::vector<char*> envp;
	for (size_t i = 0; i < envVars.size(); ++i) {
		envp.push_back(const_cast<char*>(envVars[i].c_str()));
	}
	envp.push_back(NULL);

	std::string executable;
	std::vector<std::string> args;

	if (scriptPath.substr(scriptPath.find_last_of('.') + 1) == "py") {
		executable = "/usr/bin/python3";
		args.push_back("python3");
		args.push_back(scriptPath);
	}
	else if (scriptPath.substr(scriptPath.find_last_of('.') + 1) == "php") {
		executable = "/usr/bin/php-cgi";
		args.push_back("php-cgi");
		args.push_back(scriptPath);
	} else {
		std::cerr << "Unsupported script type" << std::endl;
		exit(1);
	}

	std::vector<char*> argv;
	for (size_t i = 0; i < args.size(); ++i) {
		argv.push_back(const_cast<char*>(args[i].c_str()));
	}
	argv.push_back(NULL);

	if (execve(executable.c_str(), argv.data(), envp.data()) == -1) {
		std::cerr << "execve failed: " << strerror(errno) << std::endl;
		exit(EXIT_FAILURE);
	}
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
	
	std::string remainingOutput;
	std::string line;
	while (std::getline(iss, line)) {
		remainingOutput += line + "\n";
	}
	
	std::string finalResponse = statusLine + "\r\n" + remainingOutput + "Connection: close\r\n";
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
	
	if (cgiOutput.find("Status:") != std::string::npos) {
		std::string processedOutput = processCGIOutput(cgiOutput);
		return (processedOutput);
	}

	return (createResponse(cgiOutput, "text/html", ""));
}