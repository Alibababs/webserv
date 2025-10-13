#include "Response.hpp"

Response::Response(const Request &request) : _server(request.getServer())
{
	_response = "";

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
			_sendErrorResponse(999);
	}
}

Response::~Response() {}

const std::string &Response::getResponse() const { return _response; }

void Response::_handleGetRequest(const Request &request)
{
	std::string serving_dir = _server->getRoot();
	std::string path = request.getPath();
	path = serving_dir + path;

	// CHECK IF FILE IS DIR;
	// IF DIR --> DIRECTORY LISTING;
	// ELSE --> BELOW CODE;
	std::cout << "PATH: [" << path << "]" << std::endl;

	struct stat s;
	if (stat(path.c_str(), &s) == 0)
	{
		if (s.st_mode & S_IFDIR)
		{
			_handleDirectoryListing(request);
			return ;
		}
	}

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
	return ;
}

void Response::_handleDirectoryListing(const Request &request)
{
	const Location	*loc = request.getLocation();
	std::string serving_dir = _server->getRoot();

	if (loc->getIndex().size() != 0)
	{
		for (size_t i = 0; i < loc->getIndex().size(); i++)
		{
			std::string new_path;
			if (request.getPath()[request.getPath().size()] != '/' && loc->getIndex()[i][loc->getIndex()[i].size()] != '/')
				new_path = serving_dir + request.getPath() + '/' + loc->getIndex()[i];
			else
				new_path = serving_dir + request.getPath() + loc->getIndex()[i];
			std::ifstream file(new_path.c_str());
			if (file.is_open())
			{
				std::stringstream buffer;
				buffer << file.rdbuf();
				file.close();
				_sendResponse(200, buffer.str(), _getContentType(new_path));
				return ;
			}
		}
		_sendErrorResponse(404);
		return ;
	}
	else if (loc->getAutoindex() == true)
	{
		DIR *dir;
		struct dirent *ent;
		std::string new_path = serving_dir + request.getPath();
		dir = opendir(new_path.c_str());

		std::stringstream body;
		body << "<html><body><h1>Index of " + request.getPath() + "</h1>";
		while ((ent = readdir(dir)) != NULL)
			body << "<ul>--> " << ent->d_name << "</ul>";
		body << "</body></html>";

		_sendResponse(200, body.str(), "text/html");
		return ;
	}
	else
		_sendErrorResponse(404);
}

void Response::_handlePostRequest(const Request &request)
{
	std::string serving_dir = _server->getRoot();
	std::string path = serving_dir + request.getPath();
	std::cout << path << std::endl;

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
	std::string serving_dir = _server->getRoot();
	std::string path = serving_dir + request.getPath();
	std::cout << path << std::endl;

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
	// Maybe more error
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
	case 999:
		return "Method Unimplemented";
	default:
		return "Unknown Status";
	}
}

void Response::_sendErrorResponse(int statusCode)
{
	std::map<int, std::string> error_pages = _server->getErrorPages();
	std::map<int, std::string>::iterator it = error_pages.find(statusCode);

	while (it != error_pages.end()) //Found a .conf redirection page
	{
		std::cout << "FOUND ERROR PAGE" << std::endl;
		std::string error_file = it->second;
		std::ifstream file(error_file.c_str());
		std::stringstream buffer;
		if (!file.is_open())
			break;
		buffer << file.rdbuf();
		file.close();
		_sendResponse(statusCode, buffer.str(), "text/html");
		return ;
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
