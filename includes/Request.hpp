#ifndef PARSE_REQUEST_HPP
#define PARSE_REQUEST_HPP

#include "../includes/main.hpp"
// #include "../includes/WebServer.hpp"
// #include "../includes/Server.hpp"

class Request
{
private:
	std::string _method; // GET / POST / DELETE
	std::string _path;
	std::string _protocol;
	std::string _body;
	std::map<std::string, std::string> _headers;
	Server _server;

	// Server _server;

	void _parseRequest(const std::string &buffer);
	void _findServer(const std::vector<Server *> &servers);
	bool _verifyContentLength(void);
	// bool _verifyAllowedMethods(void);

public:
	Request(const std::string &buffer, const std::vector<Server *> &servers);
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
