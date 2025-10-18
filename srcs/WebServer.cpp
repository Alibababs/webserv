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
    {
        _cleanupClient(_servers[i]->getFd());
        // _epoll.remove(_servers[i]->getFd());
        // close(_servers[i]->getFd());
        delete _servers[i];
    }
}

void WebServer::_cleanupClient(int clientFd)
{
    _epoll.remove(clientFd);
    close(clientFd);
    _dataRecv.erase(clientFd);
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
    _dataRecv[clientFd] = "";
}

static bool recvIsComplete(const std::string &bufferStr)
{
    std::string buffer = bufferStr;
    strTolower(buffer);

    size_t headerEnd = buffer.find("\r\n\r\n");
    if (headerEnd == std::string::npos)
        return false;

    if (buffer.find("transfer-encoding: chunked") != std::string::npos)
        if (buffer.find("0\r\n\r\n", headerEnd) == std::string::npos)
            return false;

    size_t pos = buffer.find("content-length:");
    if (pos == std::string::npos)
        return true;

    size_t end = buffer.find("\r\n", pos);
    if (end == std::string::npos)
        return false;

    std::string line = buffer.substr(pos, end - pos);
    std::cout << line << std::endl;
    size_t colon = line.find(":");
    if (colon == std::string::npos)
        return false;

    std::string value = line.substr(colon + 1);
    if (!value.empty() && (isspace(value[0])))
        value.erase(0, 1);

    int contentLength = std::atoi(value.c_str());
    size_t totalExpected = headerEnd + 4 + contentLength;
    if (buffer.size() < totalExpected)
        return false;

    return true;
}

void WebServer::_handleClientEvent(int clientFd, Epoll &epoll)
{
    char buffer[BUFFER_SIZE + 1];
    ssize_t bytesRead = recv(clientFd, buffer, BUFFER_SIZE, 0);
    if (bytesRead < 0)
    {
        std::cerr << "Error: recv failed" << std::endl;
        _cleanupClient(clientFd);
        return;
    }
    else if (bytesRead == 0)
    {
        _epoll.remove(clientFd);
        _dataRecv.erase(clientFd);
        close(clientFd);
        return;
    }
    else
    {
        buffer[bytesRead] = '\0';
        std::string bufferStr = buffer;
        _dataRecv[clientFd] += bufferStr;

        // std::cout << "Request received: " << std::endl
        //         << bufferStr << std::endl; // Show request (delete later)

        if (recvIsComplete(_dataRecv[clientFd]) == false)
            return;

        // std::cout << "Host: " << _servers[0]->getHost() << std::endl;
        Request req(_dataRecv[clientFd], _servers);

        if (!epoll.modify(clientFd, EPOLLOUT))
        {
            std::cerr << "Failed to modify client fd to EPOLLOUT, closing connection" << std::endl;
            _cleanupClient(clientFd);
            return;
        }

        Response response(req);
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
        _cleanupClient(clientFd);
    }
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
            if (events[i].events & (EPOLLIN | EPOLLOUT))
            {
                if (isServerSocket)
                    _handleNewConnection(server, _epoll);
                else
                    _handleClientEvent(fd, _epoll);
            }
            else if (events[i].events & (EPOLLHUP | EPOLLERR))
                _cleanupClient(fd);
        }
    }
}
