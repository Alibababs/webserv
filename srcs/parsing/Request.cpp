#include "../../includes/Request.hpp"

Request::Request(const std::string &buffer, const std::vector<Server *> &servers) : _status_code(0)
{
	_parseRequest(buffer);
	std::cout << "Request: " << *this << std::endl;
	_selectServer(servers);
	_verifyContentLength();
	_verifyAllowedMethods();
}

Request::~Request(void) {};

const std::string &Request::getMethod() const { return _method; }
const std::string &Request::getPath() const { return _path; }
const std::string &Request::getProtocol() const { return _protocol; }
const std::string &Request::getBody() const { return _body; }
const std::map<std::string, std::string> &Request::getHeaders() const { return _headers; }
const Server *Request::getServer() const { return _server; }
int Request::getStatusCode() const { return _status_code; }

static void strTolower(std::string &str)
{
	for (size_t i = 0; i < str.size(); i++)
		str[i] = std::tolower(str[i]);
}

void Request::_parseRequest(const std::string &buffer)
{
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
	if (_method != "GET")
	{
		i += 2;
		size_t j = i;
		i = buffer.size();
		_body = buffer.substr(j, i - j);
	}

	if (_protocol.empty())
	{
		_status_code = 400;
		return ;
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

	if (_method == "GET") //GET doesn't need content-length or transfer-encoding
		return ;

	if (it == _headers.end() && it2 == _headers.end()) //If request doesn't have any, error 411:Length Required
	{
		_status_code = 411;
		return ;
	}

	if (it != _headers.end()) // Compare content-length with body size
	{
		size_t content_length;
		std::stringstream value(it->second);
		value >> content_length;


		if (_body.size() > _server->getClientMaxBodySize())
		{
			_status_code = 413;
			return ;
		}

		if (content_length != _body.size())
		{
			_status_code = 411;
			return ;
		}
		return ;
	}
	// Didn't found compare-length header
}

void Request::_verifyAllowedMethods(void)
{
	std::vector<Location *> locs = _server->getLocations();
	for (size_t i = 0; i < locs.size(); i++)
	{
		if (_path.find(locs[i]->getPath()) == 0)
		{
			//Found location block
			for (size_t j = 0; j < locs[i]->getMethods().size(); j++)
			{
				if (locs[i]->getMethods()[j] == _method)
					return ; //Requested method is authorized
			}
			//Requested method not found
			_status_code = 405;
			return ;
		}
	}
	_status_code = 405;
	return ; //Didn't found location block
}

void Request::_selectServer(const std::vector<Server *> _servers)
{
	std::map<std::string, std::string>::iterator it;
	it = _headers.find("host");

	if (it == _headers.end())
	{
		_status_code = 400; //Host header is missing, sending Bad Request
		return ;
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
				return ;
			}
		}
	}
	_server = _servers[0];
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
