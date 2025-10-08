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
	std::string	_body;
	std::map<std::string, std::string> _headers;

	void _parseRequest(const std::string &buffer);
	bool _verifyRequest(void);

public:
	Request(const std::string &buffer);
	~Request(void);

	// Getter
	const std::string &getMethod() const;
	const std::string &getPath() const;
	const std::string &getProtocol() const;
	const std::string &getBody() const;
	const std::map<std::string, std::string> &getHeaders() const;
};

std::ostream &operator<<(std::ostream &os, const Request &req);

#endif
