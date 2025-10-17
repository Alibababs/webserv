#include "../../includes/Request.hpp"

Request::Request(const std::string &buffer, const std::vector<Server *> &servers) : _status_code(0), _dir_listing(false)
{
	_parseRequest(buffer);
	_selectServer(servers);
	_selectLocation();
	_checkRedirections();
	_checkDirectory();
	_verifyContentLength();
	_verifyAllowedMethods();
	std::cout << "Request: " << *this << std::endl;
}

Request::~Request(void) {};

const std::string &Request::getMethod() const { return _method; }
const std::string &Request::getPath() const { return _path; }
const std::string &Request::getProtocol() const { return _protocol; }
const std::string &Request::getBody() const { return _body; }
const std::map<std::string, std::string> &Request::getHeaders() const { return _headers; }
const Server *Request::getServer() const { return _server; }
const Location *Request::getLocation() const { return _location; }
int Request::getStatusCode() const { return _status_code; }
bool Request::getDirListing() const { return _dir_listing; }

void Request::_checkDirectory(void)
{
	std::string path_test = _server->getRoot() + _path;

	struct stat s;
	if (stat(path_test.c_str(), &s) == 0)
	{
		if (s.st_mode & S_IFDIR)
		{
			if (_location->getIndex().size() != 0)
			{
				for (size_t i = 0; i < _location->getIndex().size(); i++)
				{
					path_test = _server->getRoot() + _path + _location->getIndex()[i];
					if (access(path_test.c_str(), F_OK) == 0)
					{
						_path = path_test;
						return ;
					}
				}
			}
			if (_location->getAutoindex() == true)
			{
				_path = _server->getRoot() + _path;
				_dir_listing = true;
				return ;
			}
			_status_code = 404;
		}
		else
		{
			_path = _server->getRoot() + _path;
			return ;
		}
	}
}

void Request::_checkRedirections(void)
{
	std::map<std::string, std::string> redirections = _location->getRedirections();

	std::map<std::string, std::string>::iterator it = redirections.find(_path);
	if (it != redirections.end()) // Redirection for this path
	{
		_path = it->second;
		_selectLocation();
		return;
	}
	// No redirections for this path
}

void Request::_parseRequest(const std::string &buffer)
{
	if (buffer == "\r\n")
	{
		_status_code = 400;
		return;
	}

	// Get first line (Method + Path + Protocol)
	size_t i = buffer.find_first_of("\r\n", 0);
	std::string fline = buffer.substr(0, i);
	std::istringstream iss(fline);
	iss >> _method >> _path >> _protocol;
	i += 2;

	// Store key-pairs header values into map
	while (i < buffer.size() && buffer[i] != '\r')
	{
		size_t j = i;
		while (buffer[i] != ':')
			i++;
		std::string key = buffer.substr(j, i - j);
		while (isspace(buffer[i]) || buffer[i] == ':')
			i++;
		j = i;
		i = buffer.find_first_of("\r\n", j);
		std::string value = buffer.substr(j, i - j);
		strTolower(key);
		strTolower(value);
		_headers.insert(std::make_pair(key, value));
		i += 2;
	}

	// Get request's body;
	if (_method != "GET" && i < buffer.size())
	{
		i += 2;
		size_t j = i;
		i = buffer.size();
		_body = buffer.substr(j, i - j);
	}

	if (_protocol.empty() || _protocol != "HTTP/1.1")
	{
		_status_code = 400;
		return;
	}
	// std::cout << "Parsed Request: " << std::endl
	// 		  << *this << std::endl; // Show parsed request (delete later)
}

void Request::_verifyContentLength(void)
{
	// Check if content-length OR transfer-encoding exists --> if not, BAD_REQUEST
	std::map<std::string, std::string>::iterator it;
	std::map<std::string, std::string>::iterator it2;
	it = _headers.find("content-length");
	it2 = _headers.find("transfer-encoding");

	if (_method == "GET" || _method == "DELETE") // GET doesn't need content-length or transfer-encoding
		return;

	if (it == _headers.end() && it2 == _headers.end()) // If request doesn't have any, error 411:Length Required
	{
		_status_code = 411;
		return;
	}

	if (it != _headers.end()) // Compare content-length with body size
	{
		size_t content_length;
		std::stringstream value(it->second);
		value >> content_length;

		if (_body.size() > _server->getClientMaxBodySize())
		{
			_status_code = 413;
			return;
		}

		if (content_length != _body.size())
		{
			_status_code = 411;
			return;
		}
		return;
	}
	// Didn't found compare-length header
}

void Request::_verifyAllowedMethods(void)
{
	for (size_t i = 0; i < _location->getMethods().size(); i++)
	{
		if (_method == _location->getMethods()[i])
			return;
	}
	_status_code = 405;
}

void Request::_selectServer(const std::vector<Server *> _servers)
{
	std::map<std::string, std::string>::iterator it;
	it = _headers.find("host");
	if (it == _headers.end())
	{
		_server = _servers[0];
		_status_code = 400; // Host header is missing, sending Bad Request
		return;
	}

	std::string host = it->second.substr(0, it->second.find(':'));
	std::vector<Server *>::const_iterator it2;
	for (it2 = _servers.begin(); it2 != _servers.end(); it2++)
	{
		for (size_t i = 0; i < (*it2)->getServerNames().size(); i++)
		{
			if (host == (*it2)->getServerNames()[i])
			{
				_server = *it2;
				return;
			}
		}
	}

	std::string portStr = it->second.substr(it->second.find(':') + 1, it->second.size());
	unsigned int port = atoi(portStr.c_str());
	std::vector<Server *>::const_iterator it3;
	for (it3 = _servers.begin(); it3 != _servers.end(); it3++)
	{
		if (port == (*it3)->getPort())
		{
			// std::cout << (*it3)->getPort() << std::endl;
			_server = *it3;
			return;
		}
	}
	_server = _servers[0]; // sure of this ?
}

void Request::_selectLocation(void)
{
	size_t prev_loc = 0;

	std::vector<Location *> location = _server->getLocations();
	for (size_t i = 0; i < location.size(); i++)
	{
		std::string loc_path = location[i]->getPath();

		if (_path.find(loc_path) == 0 && loc_path.length() > prev_loc)
		{
			prev_loc = loc_path.length();
			_location = location[i];
		}
	}
	// std::cout << "Selected location: [" << _location->getPath() << "]" << std::endl;
	// _location = _server->getLocations()[0]; //Why did i put that here?
}

std::ostream &operator<<(std::ostream &os, const Request &req)
{
	os << "Method -> [" << req.getMethod() << "]" << std::endl
	   << "Path -> [" << req.getPath() << "]" << std::endl
	   << "Protocol -> [" << req.getProtocol() << "]" << std::endl;
	for (std::map<std::string, std::string>::const_iterator it = req.getHeaders().begin(); it != req.getHeaders().end(); ++it)
	{
		os << "[" << it->first << "] -> [" << it->second << "]" << std::endl;
	}
	os << "Body: {\n"
	   << req.getBody() << "\n}" << std::endl;
	return os;
}
