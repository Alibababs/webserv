#ifndef WEBSERVER_HPP
#define WEBSERVER_HPP

#include "main.hpp"
#include "Epoll.hpp"
#include "Server.hpp"
#include "Request.hpp"

class WebServer
{
private:
	Epoll _epoll;
	std::vector<Server *> _servers;

	void _handleNewConnection(Server *server, Epoll &epoll);
	void _handleClientEvent(int clientFd, Epoll &epoll);
	void _handleClientWrite(int clientFd, Epoll &epoll);

public:
	WebServer(const std::string &configFile);
	~WebServer();

	void run();
};

#endif
