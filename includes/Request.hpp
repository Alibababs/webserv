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
	const Server *_server;

	int _status_code;

	void _parseRequest(const std::string &buffer);
	void _verifyContentLength(void);
	void _verifyAllowedMethods(void);

public:
	Request(const std::string &buffer, const Server *server);
	~Request(void);

	// Getter
	const std::string &getMethod() const;
	const std::string &getPath() const;
	const std::string &getProtocol() const;
	const std::string &getBody() const;
	const std::map<std::string, std::string> &getHeaders() const;
	const Server *getServer() const;
	int getStatusCode() const;
};

std::ostream &operator<<(std::ostream &os, const Request &req);

#endif
