#ifndef WEBSERVER_HPP
#define WEBSERVER_HPP

#include "main.hpp"
#include "Epoll.hpp"
#include "Server.hpp"
#include "Request.hpp"
#include "Response.hpp"

class WebServer
{
private:
	Epoll _epoll;
	std::vector<Server *> _servers;
	std::map<int, Request> _clientRequests;
	std::map<int, Server *> _clientFdToServer;
	std::map<int, std::string> _dataRecv;

	void _cleanClientFd(int clientFd);

	void _handleNewConnection(Server *server, Epoll &epoll);
	void _handleClientEvent(int clientFd, Epoll &epoll);
	void _handleClientWrite(int clientFd);

public:
	WebServer(const std::string &configFile);
	~WebServer();

	void run();
};

#endif
