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
	const Location *_location;

	int _status_code;
	bool _dir_listing;

	void _parseRequest(const std::string &buffer);
	void _verifyContentLength(void);
	void _verifyAllowedMethods(void);
	void _selectServer(const std::vector<Server *> _servers);
	void _selectLocation(void);
	void _checkRedirections(void);
	void _checkDirectory(void);
	void _unchunkBody(void);

public:
	Request(const std::string &buffer, const std::vector<Server *> &servers);
	~Request(void);

	// Getter
	const std::string &getMethod() const;
	const std::string &getPath() const;
	const std::string &getProtocol() const;
	const std::string &getBody() const;
	const std::map<std::string, std::string> &getHeaders() const;
	const Server *getServer() const;
	const Location *getLocation() const;
	int getStatusCode() const;
	bool getDirListing() const;
};

std::ostream &operator<<(std::ostream &os, const Request &req);

#endif
