#include "../../includes/Request.hpp"

Request::Request(const std::string &buffer, std::vector<Server *> servers)
{
	_parseRequest(buffer);
	_findServer(servers);
}

Request::~Request(void) {};

const std::string &Request::getMethod() const { return _method; }
const std::string &Request::getPath() const { return _path; }
const std::string &Request::getProtocol() const { return _protocol; }
const std::map<std::string, std::string> &Request::getHeaders() const { return _headers; }

static void strTolower(std::string &str)
{
	for (size_t i = 0; i < str.size(); i++)
		str[i] = std::tolower(str[i]);
}

void Request::_findServer(const std::vector<Server *> servers)
{
	std::map<std::string, std::string>::iterator it;
	it = _headers.find("host");
	std::string host = it->second;
	size_t end = host.size();
	size_t start = host.find_last_of(":");
	host = host.substr(start + 1, end - start);
	for (size_t i = 0; i < servers.size(); i++)
	{
		if (servers[i]->getPort() == strtoul(host.c_str(), NULL, 10))
		{
			std::cout << "WORKING" << std::endl;
			// _server = servers[i];
			break;
		}
	}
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

	// std::cout << "Parsed Request: " << std::endl
	// 		  << *this << std::endl; // Show parsed request (delete later)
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
	return os;
}