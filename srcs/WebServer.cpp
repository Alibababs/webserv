#include "WebServer.hpp"

WebServer::WebServer(const std::string &configFile) 
{
    parsing(configFile, _servers);
    for (size_t i = 0; i < _servers.size(); i++) 
	{
        _servers[i]->initSockets();
        _epoll.add(_servers[i]->getFd(), EPOLLIN);
    }
}

WebServer::~WebServer() 
{
    for (size_t i = 0; i < _servers.size(); i++)
        delete _servers[i];
}

void WebServer::_handleNewConnection(Server* server, Epoll& epoll) 
{
    int clientFd = accept(server->getFd(), NULL, NULL);
    if (clientFd < 0)
        throw std::runtime_error("Error: accept failed");

    Server::setNonBlocking(clientFd);
    epoll.add(clientFd, EPOLLIN);

    std::cout << "Connection accepted on server port "
              << server->getPort() << std::endl;
}

void WebServer::_handleClientEvent(int clientFd, Epoll& epoll)
{
    char buffer[BUFFER_SIZE + 1];
    ssize_t bytesRead = recv(clientFd, buffer, BUFFER_SIZE, 0);
    if (bytesRead < 0)
        throw std::runtime_error("Error: recv failed");
    else if (bytesRead == 0) 
	{
        epoll.remove(clientFd);
        close(clientFd);
        std::cout << "Connection closed" << std::endl;
    }
    else 
	{
        buffer[bytesRead] = '\0';

		// HERE NEED PARSE REQUEST AND GENERATE RESPONSE (delete later this code)
        std::ifstream file("./file/index.html");
        if (!file.is_open())
            throw std::runtime_error("Error: cannot open index.html");

        std::stringstream contentStream;
        contentStream << file.rdbuf();
        std::string body = contentStream.str();
        file.close();

        std::stringstream responseStream;
        responseStream << "HTTP/1.1 200 OK\r\n";
        responseStream << "Content-Type: text/html\r\n";
        responseStream << "Content-Length: " << body.size() << "\r\n";
        responseStream << "Connection: close\r\n";
        responseStream << "\r\n"; // Fin des headers
        responseStream << body;

        std::string response = responseStream.str();

        std::cout << "Request received:\n" << buffer << std::endl; // Show request (delete later)

        if (send(clientFd, response.c_str(), response.size(), 0) < 0)
            throw std::runtime_error("Error: send failed"); // Send response
    }
}

void WebServer::run() 
{
    struct epoll_event events[MAX_EVENTS];
    while (!sigintSignal) 
	{
        int n = _epoll.wait(events, MAX_EVENTS);
        for (int i = 0; i < n; i++) 
		{
            int fd = events[i].data.fd;
            bool isServerSocket = false;
            Server* server = NULL;

            for (size_t j = 0; j < _servers.size(); j++) 
			{
                if (_servers[j]->getFd() == fd) 
				{
                    isServerSocket = true;
					server = _servers[j];
                    break;
                }
            }
            if (events[i].events & EPOLLIN) 
			{
                if (isServerSocket)
                    _handleNewConnection(server, _epoll);
                else
                    _handleClientEvent(fd, _epoll);
            }
            if (events[i].events & (EPOLLHUP | EPOLLERR))
            {
                _epoll.remove(fd);
                close(fd);
                std::cout << "Connection closed due to error" << std::endl;
            }
        }
    }
}
