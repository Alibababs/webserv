#ifndef PARSE_REQUEST_HPP
#define PARSE_REQUEST_HPP

#include "../includes/main.hpp"
#include <sstream>

class Request
{
private:
	std::string _method; // GET / POST / DELETE
	std::string _path;
	std::string _protocol;
	std::map<std::string, std::string> _headers;

public:
	Request(char *buffer);
	~Request(void);
};

#endif
