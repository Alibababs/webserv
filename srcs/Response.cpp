#include "Response.hpp"

Response::Response(const Request &request) : _server(request.getServer())
{
	_response = "";

	// std::cout << "Request: " << request << std::endl;

	std::string method = request.getMethod();
	int status_code = request.getStatusCode();

	if (status_code != 0)
		_sendErrorResponse(status_code);
	else
	{
		if (method == "GET")
			_handleGetRequest(request);
		else if (method == "POST")
			_handlePostRequest(request);
		else if (method == "DELETE")
			_handleDeleteRequest(request);
		else
			_sendErrorResponse(501);
	}
}

Response::~Response() {}

const std::string &Response::getResponse() const { return _response; }

void Response::_handleGetRequest(const Request &request)
{
	std::string path = request.getPath();

	if (request.getDirListing() == true)
	{
		_handleDirectoryListing(request);
		return;
	}
	else
	{
		std::ifstream file(path.c_str());
		if (!file.is_open())
		{
			_sendErrorResponse(404);
			return;
		}
		std::stringstream buffer;
		buffer << file.rdbuf();
		file.close();
		_sendResponse(200, buffer.str(), _getContentType(path));
		return;
	}
}

void Response::_handleDirectoryListing(const Request &request)
{

	DIR *dir;
	struct dirent *ent;
	dir = opendir(request.getPath().c_str());

	std::string path_without_root = request.getPath().substr(_server->getRoot().length(), request.getPath().length());

	std::stringstream body;
	body << "<html><body><h1>Index of " + path_without_root + "</h1>";
	while ((ent = readdir(dir)) != NULL)
		body << "<ul>--> " << ent->d_name << "</ul>";
	body << "</body></html>";
	_sendResponse(200, body.str(), "text/html");
}

void Response::_handlePostRequest(const Request &request)
{
	std::string path = request.getPath();
	// std::cout << path << std::endl;

	if (access(path.c_str(), F_OK) == 0)
	{
		_sendErrorResponse(409);
		return;
	};
	std::ofstream ofs(path.c_str());
	if (ofs.is_open())
	{
		ofs << request.getBody();
	}
	else
	{
		_sendErrorResponse(403);
		return;
	}

	std::string body = "<html><body><h1>201 OK</h1><p>File " + path + " created.</ p></ body> < / html > ";
	_sendResponse(201, body, "text/html");
}

void Response::_handleDeleteRequest(const Request &request)
{
	std::string path = request.getPath();
	// std::cout << path << std::endl;

	struct stat s;
	if (stat(path.c_str(), &s) != 0)
	{
		_sendErrorResponse(404);
		return;
	}
	if (S_ISDIR(s.st_mode))
	{
		_sendErrorResponse(405);
		return;
	}
	if (access(path.c_str(), W_OK) != 0)
	{
		_sendErrorResponse(403);
		return;
	}
	if (std::remove(path.c_str()) != 0)
	{
		_sendErrorResponse(500);
		return;
	}

	std::string body = "<html><body><h1>200 OK</h1><p>File " + path + " deleted.</ p></ body> < / html > ";
	_sendResponse(200, body, "text/html");
}

std::string Response::_getContentType(const std::string &path)
{
	size_t dot = path.find_last_of('.');

	std::string ext = path.substr(dot + 1);
	if (ext == "html")
		return "text/html";
	if (ext == "css")
		return "text/css";
	if (ext == "png")
		return "image/png";
	if (ext == "jpg" || ext == "jpeg")
		return "image/jpeg";
	if (ext == "gif")
		return "image/gif";
	return "application/octet-stream"; // type MIME by default
}

std::string Response::_getStatusMessage(int statusCode)
{
	switch (statusCode)
	{
	case 200:
		return "OK";
	case 201:
		return "Created";
	case 400:
		return "Bad Request";
	case 404:
		return "Not Found";
	case 405:
		return "Method Not Allowed";
	case 409:
		return "Conflict";
	case 411:
		return "Length Required";
	case 413:
		return "Content Too Large";
	case 501:
		return "Not Implemented";
	default:
		return "Unknown Status";
	}
}

void Response::_sendErrorResponse(int statusCode)
{
	std::map<int, std::string> error_pages = _server->getErrorPages();
	std::map<int, std::string>::iterator it = error_pages.find(statusCode);

	while (it != error_pages.end()) // Found a .conf redirection page
	{
		std::string error_file = it->second;
		std::ifstream file(error_file.c_str());
		std::stringstream buffer;
		if (!file.is_open())
			break;
		buffer << file.rdbuf();
		file.close();
		_sendResponse(statusCode, buffer.str(), "text/html");
		return;
	}

	std::string statusMessage = _getStatusMessage(statusCode);
	std::stringstream responseStream;

	responseStream << "HTTP/1.1 " << statusCode << " " << statusMessage << "\r\n";
	responseStream << "Content-Type: text/html\r\n";
	responseStream << "Connection: close\r\n";
	responseStream << "\r\n";
	responseStream << "<html><body><h1>" << statusCode << " " << statusMessage << "</h1></body></html>";

	_response = responseStream.str();
}

void Response::_sendResponse(int statusCode, const std::string &body, const std::string &contentType)
{
	std::string statusMessage = _getStatusMessage(statusCode);
	std::stringstream responseStream;

	responseStream << "HTTP/1.1 " << statusCode << " " << statusMessage << "\r\n";
	responseStream << "Content-Type: " << contentType << "\r\n";
	responseStream << "Content-Length: " << body.size() << "\r\n";
	responseStream << "Connection: close\r\n\r\n";
	responseStream << body;

	_response = responseStream.str();
}

std::string Response::formatCGIResponse(const std::string &cgiOutput, bool success)
{
	if (!success || cgiOutput.empty())
	{
		std::stringstream ss;
		ss << "HTTP/1.1 500 Internal Server Error\r\n";
		ss << "Content-Type: text/html\r\n";
		ss << "Connection: close\r\n\r\n";
		ss << "<html><body><h1>500 Internal Server Error</h1></body></html>";
		return ss.str();
	}

	if (cgiOutput.find("HTTP/") == 0)
		return cgiOutput;

	if (cgiOutput.find("Content-Type:") != std::string::npos ||
		cgiOutput.find("content-type:") != std::string::npos)
		return "HTTP/1.1 200 OK\r\n" + cgiOutput;

	std::stringstream ss;
	ss << "HTTP/1.1 200 OK\r\n";
	ss << "Content-Type: text/html\r\n";
	ss << "Content-Length: " << cgiOutput.size() << "\r\n";
	ss << "Connection: close\r\n\r\n";
	ss << cgiOutput;
	return ss.str();
}

std::string Response::formTimeoutResponse()
{
	std::string body =
		"<html>\n"
		"<head>\n"
		"    <title>408 Request Timeout</title>\n"
		"</head>\n"
		"<body>\n"
		"    <h1>408 Request Timeout</h1>\n"
		"    <p>Failed to process request in time. Please try again.</p>\n"
		"</body>\n"
		"</html>\n";

	std::stringstream ss;
	ss << "HTTP/1.1 408 Request Timeout\r\n";
	ss << "Content-Type: text/html\r\n";
	ss << "Content-Length: " << body.size() << "\r\n";
	ss << "Connection: close\r\n\r\n";
	ss << body;

	return ss.str();
}
