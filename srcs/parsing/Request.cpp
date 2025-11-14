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
	// std::cout << "Request: " << *this << std::endl;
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
	std::string path_with_root = _server->getRoot() + _path;

	struct stat s;
	if (stat(path_with_root.c_str(), &s) == 0 && S_ISDIR(s.st_mode))
	{
		if (_method != "DELETE" && !_location->getIndex().empty())
		{
			for (size_t i = 0; i < _location->getIndex().size(); i++)
			{
				if (path_with_root[path_with_root.size()] != '/')
					path_with_root.append("/");
				std::string index_path = path_with_root + _location->getIndex()[i];
				if (access(index_path.c_str(), F_OK) == 0)
				{
					_path = index_path;
					return;
				}
			}
		}
		if (_location->getAutoindex())
		{
			_path = path_with_root;
			_dir_listing = true;
			return;
		}
		_status_code = 404;
	}
	else
	{
		_path = path_with_root;
	}
	// std::cout << _path << std::endl;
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

	std::map<std::string, std::string>::iterator it = _headers.find("transfer-encoding");
	if (it != _headers.end() && it->second.find("chunked") != std::string::npos)
		_unchunkBody();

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
	if (_method != "POST" && _method != "DELETE" && _method != "GET")
		_status_code = 501;
	else
		_status_code = 405;
}

void Request::_selectServer(const std::vector<Server *> _servers)
{
	std::map<std::string, std::string>::iterator host_it = _headers.find("host");
	if (host_it == _headers.end())
	{
		_server = _servers[0];
		_status_code = 400;
		return;
	}

	std::string host_header = host_it->second;
	std::string host = host_header.substr(0, host_header.find(':'));
	size_t colon = host_header.find(':');
	unsigned int port;
	if (colon != std::string::npos)
		port = atoi(host_header.substr(colon + 1).c_str());

	std::vector<Server *> same_port;
	for (std::vector<Server *>::const_iterator it = _servers.begin(); it != _servers.end(); it++)
		if ((*it)->getPort() == port)
			same_port.push_back(*it);

	if (same_port.size() == 1)
	{
		_server = same_port[0];
		return;
	}
	// If servers have a same port -> select by server_name
	for (std::vector<Server *>::const_iterator it = same_port.begin();
		 it != same_port.end(); it++)
	{
		const std::vector<std::string> &server_names = (*it)->getServerNames();
		for (size_t i = 0; i < server_names.size(); i++)
		{
			if (host == server_names[i])
			{
				_server = *it;
				return;
			}
		}
	}
	_server = same_port[0];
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
	std::cout << "Selected location: [" << _location->getPath() << "]" << std::endl;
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

void Request::_unchunkBody()
{
	std::string result;
	size_t i = 0;

	while (i < _body.size())
	{
		size_t endLine = _body.find("\r\n", i);
		if (endLine == std::string::npos)
			break;

		std::string chunkSizeStr = _body.substr(i, endLine - i);

		size_t semicolon = chunkSizeStr.find(';');
		if (semicolon != std::string::npos)
			chunkSizeStr = chunkSizeStr.substr(0, semicolon);

		size_t chunkSize = 0;
		std::stringstream ss;
		ss << std::hex << chunkSizeStr;
		ss >> chunkSize;

		if (chunkSize == 0)
			break;

		i = endLine + 2;
		if (i + chunkSize > _body.size())
			break;

		result += _body.substr(i, chunkSize);
		i += chunkSize + 2;
	}
	_body = result;
}
