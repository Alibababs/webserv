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
    for (std::map<int, CGIContext *>::iterator it = _cgiContexts.begin(); it != _cgiContexts.end(); it++)
    {
        delete it->second->process;
        delete it->second->request;
        delete it->second;
    }
    _cgiContexts.clear();

    for (size_t i = 0; i < _servers.size(); i++)
    {
        _cleanupClient(_servers[i]->getFd());
        delete _servers[i];
    }
}

void WebServer::_cleanupClient(int clientFd)
{
    _epoll.remove(clientFd);
    close(clientFd);
    _dataRecv.erase(clientFd);
    _clientLastActivity.erase(clientFd);
}

void WebServer::_cleanupCGI(int pipeFd)
{
    std::map<int, CGIContext *>::iterator it = _cgiContexts.find(pipeFd);
    if (it == _cgiContexts.end())
        return;

    CGIContext *ctx = it->second;
    _epoll.remove(pipeFd);
    close(pipeFd);
    delete ctx->process;
    delete ctx->request;
    delete ctx;
    _cgiContexts.erase(it);
}

void WebServer::_sendResponse(int clientFd, const std::string &response)
{
    ssize_t totalToSend = static_cast<ssize_t>(response.size());
    ssize_t totalSent = 0;

    while (totalSent < totalToSend)
    {
        ssize_t bytesSent = send(clientFd,
                                 response.c_str() + totalSent,
                                 static_cast<size_t>(totalToSend - totalSent),
                                 0);
        if (bytesSent <= 0)
        {
            std::cerr << "Error: send failed or connection closed" << std::endl;
            break;
        }
        totalSent += bytesSent;
    }
}

void WebServer::_handleCGIEvent(int pipeFd)
{
    std::map<int, CGIContext *>::iterator it = _cgiContexts.find(pipeFd);
    if (it == _cgiContexts.end())
        return;

    CGIContext *ctx = it->second;

    bool finished = ctx->process->readOutput();

    if (finished)
    {
        std::string output = ctx->process->getOutput();
        bool success = ctx->process->getSuccess();

        std::string response = Response::formatCGIResponse(output, success);
        _sendResponse(ctx->clientFd, response);

        int clientFd = ctx->clientFd;
        _cleanupCGI(pipeFd);
        _cleanupClient(clientFd);
    }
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

static bool isCGIRequest(const Request &request)
{
    std::map<std::string, std::string> cgi_conf = request.getServer()->getCgi();
    if (cgi_conf.empty())
        return false;

    std::string path = request.getPath();

    for (std::map<std::string, std::string>::iterator it = cgi_conf.begin(); it != cgi_conf.end(); ++it)
    {
        std::string ext = it->first;
        if (path.length() >= ext.length() && path.substr(path.length() - ext.length()) == ext)
            return true;
    }
    return false;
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
        _cleanupClient(clientFd);
        return;
    }
    else
    {
        buffer[bytesRead] = '\0';
        std::string bufferStr = buffer;
        _dataRecv[clientFd] += bufferStr;

        // std::cout << "Request received: " << std::endl
        //   << bufferStr << std::endl; // Show request (delete later)

        _clientLastActivity[clientFd] = time(NULL);

        if (recvIsComplete(_dataRecv[clientFd]) == false)
            return;

        Request req(_dataRecv[clientFd], _servers);

        if (isCGIRequest(req) && req.getStatusCode() == 0)
        {
            try
            {
                CGIProcess *cgiProc = new CGIProcess(req);
                cgiProc->startProcess();

                CGIContext *ctx = new CGIContext;
                ctx->process = cgiProc;
                ctx->clientFd = clientFd;
                ctx->pipeFd = cgiProc->getReadFd();
                ctx->request = new Request(req);
                ctx->output = "";

                if (!epoll.add(ctx->pipeFd, EPOLLIN))
                {
                    std::cerr << "Failed to add CGI pipe to epoll" << std::endl;
                    delete ctx->process;
                    delete ctx->request;
                    delete ctx;
                    _cleanupClient(clientFd);
                    return;
                }

                _cgiContexts[ctx->pipeFd] = ctx;
                _dataRecv.erase(clientFd);

                return;
            }
            catch (std::exception &e)
            {
                std::cerr << "CGI error: " << e.what() << std::endl;
                _cleanupClient(clientFd);
                return;
            }
        }

        if (!epoll.modify(clientFd, EPOLLOUT))
        {
            std::cerr << "Failed to modify client fd to EPOLLOUT, closing connection" << std::endl;
            _cleanupClient(clientFd);
            return;
        }

        Response response(req);
        std::string responseStr = response.getResponse();

        _sendResponse(clientFd, responseStr);
        _cleanupClient(clientFd);
    }
}

void WebServer::_checkTimeout()
{
    const int TIME = TIMEOUT;
    time_t now = time(NULL);

    for (std::map<int, time_t>::iterator it = _clientLastActivity.begin(); it != _clientLastActivity.end();)
    {
        int clientFd = it->first;
        double diff = difftime(now, it->second);

        std::map<int, std::string>::iterator dataIt = _dataRecv.find(clientFd);
        if (dataIt != _dataRecv.end() && !recvIsComplete(dataIt->second))
        {
            if (diff > TIME)
            {
                std::cerr << "[Timeout] incomplete request for client " << clientFd << std::endl;
                std::string badRequest = Response::formTimeoutResponse();
                _sendResponse(clientFd, badRequest);
                _cleanupClient(clientFd);
                it = _clientLastActivity.begin();
                continue;
            }
        }
        it++;
    }
}

void WebServer::run()
{
    struct epoll_event events[MAX_EVENTS];
    while (!sigintSignal)
    {
        int n = _epoll.wait(events, MAX_EVENTS, TIMEOUT);
        if (n < 0)
            continue;
        _checkTimeout();
        for (int i = 0; i < n; i++)
        {
            int fd = events[i].data.fd;

            if (_cgiContexts.find(fd) != _cgiContexts.end())
            {
                if (events[i].events & (EPOLLIN | EPOLLHUP))
                    _handleCGIEvent(fd);
                else if (events[i].events & EPOLLERR)
                {
                    std::cerr << "CGI pipe error" << std::endl;
                    std::map<int, CGIContext *>::iterator it = _cgiContexts.find(fd);
                    if (it != _cgiContexts.end())
                    {
                        CGIContext *ctx = it->second;
                        std::string errorResponse = Response::formatCGIResponse("", false);
                        _sendResponse(ctx->clientFd, errorResponse);
                        int clientFd = ctx->clientFd;
                        _cleanupCGI(fd);
                        _cleanupClient(clientFd);
                    }
                }
                continue;
            }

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
