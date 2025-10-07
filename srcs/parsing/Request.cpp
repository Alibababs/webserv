#include "../../includes/Request.hpp"

Request::Request(char *buffer)
{
	std::string buff = buffer;

	// Get first line (Method + Path + Protocol)
	size_t i = buff.find_first_of("\r\n", 0);
	std::string fline = buff.substr(0, i);
	std::istringstream iss(fline);
	iss >> _method;
	iss >> _path;
	iss >> _protocol;
	i += 2;

	// Store key-pairs header values into map
	while (i < buff.size() && buff[i] != '\r')
	{
		size_t j = i;
		while (buff[i] != ':')
			i++;
		std::string key = buff.substr(j, i - j);
		while (isspace(buff[i]) || buff[i] == ':')
			i++;
		j = i;
		i = buff.find_first_of("\r\n", j);
		std::string value = buff.substr(j, i - j);
		_headers.insert(std::make_pair(key, value));
		i += 2;
	}

	for (std::map<std::string, std::string>::iterator it = _headers.begin(); it != _headers.end(); it++)
	{
		std::cout << "Key: [" << it->first << "] Value: [" << it->second << "]" << std::endl;
	}
}

Request::~Request(void) {};
