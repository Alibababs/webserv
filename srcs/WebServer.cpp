#include "WebServer.hpp"

WebServer::WebServer(const std::string &configFile)
{
    parsing(configFile, _servers);
    for (size_t i = 0; i < _servers.size(); i++)
    {
        _servers[i]->initSockets();
        if (!_epoll.add(_servers[i]->getFd(), EPOLLIN))
        {
            std::cerr << "Failed to add server fd " << _servers[i]->getFd()
                      << " to epoll" << std::endl;
        }
    }
}

WebServer::~WebServer()
{
    for (size_t i = 0; i < _servers.size(); i++)
        delete _servers[i];
}

void WebServer::_handleNewConnection(Server *server, Epoll &epoll)
{
    int clientFd = accept(server->getFd(), NULL, NULL);
    if (clientFd < 0)
    {
        std::cerr << "Error: accept failed on port " << server->getPort() << std::endl;
        return;
    }

    Server::setNonBlocking(clientFd);
    if (!epoll.add(clientFd, EPOLLIN))
    {
        std::cerr << "Failed to add client fd to epoll, closing connection" << std::endl;
        close(clientFd);
        return;
    }
}

void WebServer::_handleClientEvent(int clientFd, Epoll &epoll)
{
    char buffer[BUFFER_SIZE + 1];
    ssize_t bytesRead = recv(clientFd, buffer, BUFFER_SIZE, 0);
    if (bytesRead < 0)
    {
        std::cerr << "Error: recv failed" << std::endl;
        epoll.remove(clientFd);
        close(clientFd);
        return;
    }
    else if (bytesRead == 0)
    {
        epoll.remove(clientFd);
        close(clientFd);
    }
    else
    {
        buffer[bytesRead] = '\0';
        std::string bufferStr(buffer);

        std::cout << "Request received: " << std::endl
                  << bufferStr << std::endl; // Show request (delete later)

        Request req(bufferStr);

        if (bufferStr.find("\r\n\r\n") != std::string::npos)
        {
            if (!epoll.modify(clientFd, EPOLLOUT))
            {
                std::cerr << "Failed to modify client fd to EPOLLOUT, closing connection" << std::endl;
                epoll.remove(clientFd);
                close(clientFd);
            }
            return;
        }
    }
}

void WebServer::_handleClientWrite(int clientFd, Epoll &epoll)
{
    // For now just HTML page but need better response
    std::ifstream file("./file/index.html");
    if (!file.is_open())
        throw std::runtime_error("Error: could not open index.html"); // error 404 here?

    std::stringstream contentStream;
    contentStream << file.rdbuf();
    std::string body = contentStream.str();
    file.close();

    std::stringstream responseStream;
    responseStream << "HTTP/1.1 200 OK\r\n";
    responseStream << "Content-Type: text/html\r\n";
    responseStream << "Content-Length: " << body.size() << "\r\n";
    responseStream << "Connection: close\r\n";
    responseStream << "\r\n";
    responseStream << body;

    std::string response = responseStream.str();

    ssize_t bytesSent = send(clientFd, response.c_str(), response.size(), 0);
    if (bytesSent < 0)
        std::cerr << "Error: send failed" << std::endl;

    epoll.remove(clientFd);
    close(clientFd);
}

void WebServer::run()
{
    struct epoll_event events[MAX_EVENTS];
    while (!sigintSignal)
    {
        int n = _epoll.wait(events, MAX_EVENTS);
        if (n < 0)
            continue;
        for (int i = 0; i < n; i++)
        {
            int fd = events[i].data.fd;
            bool isServerSocket = false;
            Server *server = NULL;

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
            else if (events[i].events & EPOLLOUT)
            {
                _handleClientWrite(fd, _epoll);
            }
            else if (events[i].events & (EPOLLHUP | EPOLLERR))
            {
                _epoll.remove(fd);
                close(fd);
            }
        }
    }
}
