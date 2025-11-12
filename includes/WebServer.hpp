#ifndef WEBSERVER_HPP
#define WEBSERVER_HPP

#include "main.hpp"
#include "Epoll.hpp"
#include "Server.hpp"
#include "Request.hpp"
#include "Response.hpp"
#include "CGIProcess.hpp"

class CGIProcess;

struct CGIContext
{
	CGIProcess *process;
	int clientFd;
	int pipeFd;
	std::string output;
	Request *request;
};

class WebServer
{
private:
	Epoll _epoll;
	std::vector<Server *> _servers;
	std::map<int, std::string> _dataRecv;
	std::map<int, CGIContext *> _cgiContexts;
	std::map<int, time_t> _clientLastActivity;

	void _handleNewConnection(Server *server, Epoll &epoll);
	void _handleClientEvent(int clientFd, Epoll &epoll);
	void _handleCGIEvent(int pipeFd);
	void _sendResponse(int clientFd, const std::string &response);
	void _cleanupClient(int clientFd);
	void _cleanupCGI(int pipeFd);
	void _checkTimeout();

public:
	WebServer(const std::string &configFile);
	~WebServer();

	void run();
};

#endif
