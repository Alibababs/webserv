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

void WebServer::_cleanClientFd(int clientFd)
{
    _epoll.remove(clientFd);
    close(clientFd);
    _clientFdToServer.erase(clientFd);
    _clientRequests.erase(clientFd);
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
    _clientFdToServer[clientFd] = server;
}

// static void strTolower(std::string &str)
// {
//     for (size_t i = 0; i < str.size(); i++)
//         str[i] = std::tolower(str[i]);
// }

// static bool recvIsComplete(const std::string &buffer)
// {
//     std::string tmp = buffer;
//     strTolower(tmp);
//     size_t headerEnd = tmp.find("\r\n\r\n");
//     if (tmp.find("content-length") != std::string::npos || tmp.find("get") != std::string::npos)
//     {
//         if (headerEnd != std::string::npos)
//             return true;
//     }
//     if (tmp.find("transfer-encoding: chunked") != std::string::npos)
//     {
//         if (tmp.find("0\r\n\r\n", headerEnd) != std::string::npos)
//             return true;
//         return false;
//     }
//     return false;
// }

void WebServer::_handleClientEvent(int clientFd, Epoll &epoll)
{
    char buffer[BUFFER_SIZE + 1];
    ssize_t bytesRead = recv(clientFd, buffer, BUFFER_SIZE, 0);
    if (bytesRead < 0)
    {
        std::cerr << "Error: recv failed" << std::endl;
        _cleanClientFd(clientFd);
        return;
    }
    else if (bytesRead == 0)
        _cleanClientFd(clientFd);
    else
    {
        buffer[bytesRead] = '\0';
        std::string bufferStr = buffer;
        _dataRecv[clientFd] += bufferStr;

        // std::cout << "Request received: " << std::endl
        //         << bufferStr << std::endl; // Show request (delete later)

        // if (recvIsComplete(_dataRecv[clientFd]) == false)
            // return;

        Server *server = NULL;
        if (_clientFdToServer.find(clientFd) != _clientFdToServer.end())
            server = _clientFdToServer[clientFd];
		// std::cout << "Host: " << _servers[0]->getHost() << std::endl;
        Request req(bufferStr, _servers);
        _clientRequests.insert(std::make_pair(clientFd, req));

        if (!epoll.modify(clientFd, EPOLLOUT))
        {
            std::cerr << "Failed to modify client fd to EPOLLOUT, closing connection" << std::endl;
            _cleanClientFd(clientFd);
        }
    }
}

void WebServer::_handleClientWrite(int clientFd)
{
    if (_clientRequests.find(clientFd) == _clientRequests.end())
    {
        std::cerr << "Error: No request found for client" << std::endl;
        _cleanClientFd(clientFd);
        return;
    }

    Response response(_clientRequests.at(clientFd));
    std::string responseStr = response.getResponse();

    ssize_t totalToSend = static_cast<ssize_t>(responseStr.size());
    ssize_t totalSent = 0;
    while (totalSent < totalToSend)
    {
        ssize_t bytesSent = send(clientFd,
                                 responseStr.c_str() + totalSent,
                                 static_cast<size_t>(totalToSend - totalSent),
                                 0);
        if (bytesSent <= 0)
        {
            std::cerr << "Error: send failed or connection closed for client" << std::endl;
            break;
        }
        totalSent += bytesSent;
    }
    _cleanClientFd(clientFd);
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
                _handleClientWrite(fd);
            }
            else if (events[i].events & (EPOLLHUP | EPOLLERR))
                _cleanClientFd(fd);
        }
    }
}
