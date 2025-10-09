#include "Response.hpp"

Response::Response(const Request &request) : _server(request.getServer())
{
	_response = "";

	std::string method = request.getMethod();
	int status_code = request.getStatusCode();

	if (status_code != 0)
		sendErrorResponse(status_code);
	else
	{
		if (method == "GET")
			handleGetRequest(request);
		else if (method == "POST")
			handlePostRequest(request);
		else if (method == "DELETE")
			handleDeleteRequest(request);
		else
			sendErrorResponse(999);
	}
}

Response::~Response() {}

const std::string &Response::getResponse() const { return _response; }

void Response::handleGetRequest(const Request &request)
{
	std::string serving_dir = _server->getRoot(); // [+] Need to use location directive from .conf
	std::string path = request.getPath();
	if (path == "/")
		path = "/index.html";

	path = serving_dir + path;

	// CHECK IF FILE IS DIR;
	// IF DIR --> DIRECTORY LISTING;
	// ELSE --> BELOW CODE;

	// std::cout << "PATH: [" << path << "]" << std::endl;
	// struct stat s;
	// if (stat(path.c_str(), &s) == 0)
	// {
	// 	if (s.st_mode & S_IFDIR)
	// 		std::cout << "THIS IS A DIRECTORY" << std::endl; //DIR LISTING HERE
	// }

	std::ifstream file(path.c_str());
	if (!file.is_open())
	{
		sendErrorResponse(404);
		return;
	}

	std::stringstream buffer;
	buffer << file.rdbuf();
	std::string body = buffer.str();
	file.close();

	std::stringstream responseStream;
	responseStream << "HTTP/1.1 200 OK\r\n";
	responseStream << "Content-Type: " << _getContentType(path) << "\r\n";
	responseStream << "Content-Length: " << body.size() << "\r\n";
	responseStream << "Connection: close\r\n\r\n";
	responseStream << body;

	_response = responseStream.str();
}

void Response::handlePostRequest(const Request &request)
{
	(void)request;
	// TODO
}

void Response::handleDeleteRequest(const Request &request)
{
	(void)request;
	// TODO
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
	case 400:
		return "Bad Request";
	case 404:
		return "Not Found";
	case 405:
		return "Method Not Allowed";
	case 411:
		return "Length Required";
	case 413:
		return "Content Too Large";
	case 999:
		return "Method Unimplemented";
	default:
		return "Unknown Status";
	}
}

void Response::sendErrorResponse(int statusCode)
{
	std::string statusMessage = _getStatusMessage(statusCode);
	std::stringstream responseStream;

	responseStream << "HTTP/1.1 " << statusCode << " " << statusMessage << "\r\n";
	responseStream << "Content-Type: text/html\r\n";
	responseStream << "Connection: close\r\n";
	responseStream << "\r\n";
	responseStream << "<html><body><h1>" << statusCode << " " << statusMessage << "</h1></body></html>";

	_response = responseStream.str();
}
