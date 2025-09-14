#include "main.hpp"

volatile sig_atomic_t sigintSignal = 0;

void handleSignal(int signal)
{
    if (signal == SIGINT)
    {
        std::cout << std::endl << "Shutting down server..." << std::endl;
        sigintSignal = 1;
    }
}

void deleteServers(std::vector<Server*> &servers)
{
    for (size_t i = 0; i < servers.size(); i++)
        delete servers[i];
}

int main(int argc, char **argv)
{
    try 
    {
        if (argc != 2)
            throw std::invalid_argument("Usage: ./webserv <config_file>");

        signal(SIGINT, handleSignal);

        std::vector<Server*> servers;

        parsing(argv[1], servers);

        int epollFd = epoll_create1(0);
        if (epollFd < 0)
            throw std::runtime_error("Error: epoll_create1 failed");

        for (size_t i = 0; i < servers.size(); i++)
        {
            servers[i]->initSockets();
            struct epoll_event event;
            event.data.fd = servers[i]->getFd();
            event.events = EPOLLIN;
            if (epoll_ctl(epollFd, EPOLL_CTL_ADD, servers[i]->getFd(), &event) < 0)
                throw std::runtime_error("Error: epoll_ctl failed");
        }

        struct epoll_event events[MAX_EVENTS];
        while (!sigintSignal)
        {
            int n = epoll_wait(epollFd, events, MAX_EVENTS, -1);
            if (n < 0 && !sigintSignal)
                throw std::runtime_error("Error: epoll_wait failed"); 

            for (int i = 0; i < n; i++)
            {
                Server* server = static_cast<Server*>(events[i].data.ptr);
                int eventFd = -1;

                bool isServerSocket = false;
                for (size_t j = 0; j < servers.size(); j++)
                {
                    if (servers[j]->getFd() == events[i].data.fd)
                    {
                        isServerSocket = true;
                        eventFd = servers[j]->getFd();
                        server = servers[j];
                        break;
                    }
                }

                if (!isServerSocket)
                {
                    eventFd = events[i].data.fd;
                }

                if (events[i].events & EPOLLIN)
                {
                    if (isServerSocket)
                    {
                        int clientFd = accept(server->getFd(), NULL, NULL);
                        if (clientFd < 0)
                            throw std::runtime_error("Error: accept failed");
                        Server::setNonBlocking(clientFd);
                        struct epoll_event clientEvent;
                        clientEvent.data.fd = clientFd;
                        clientEvent.events = EPOLLIN;
                        if (epoll_ctl(epollFd, EPOLL_CTL_ADD, clientFd, &clientEvent) < 0)
                            throw std::runtime_error("Error: epoll_ctl failed");
                        std::cout << "Connection accepted on server port " << server->getPort() << std::endl;
                    }
                    else
                    {
                        char buffer[BUFFER_SIZE + 1];
                        ssize_t bytesRead = recv(eventFd, buffer, BUFFER_SIZE, 0);
                        if (bytesRead < 0)
                            throw std::runtime_error("Error: recv failed");
                        else if (bytesRead == 0)
                        {
                            if (epoll_ctl(epollFd, EPOLL_CTL_DEL, eventFd, NULL) < 0)
                                throw std::runtime_error("Error: epoll_ctl failed");
                            close(eventFd);
                            std::cout << "Connection closed" << std::endl;
                        }
                        else
                        {
                            buffer[bytesRead] = '\0';
                            // HERE PARSE REQUEST AND SEND RESPONSE
                            std::string respondse = "HTTP/1.1 200 OK\r\nContent-Length: 13\r\n\r\nHello, World!";
                            ssize_t bytesSent = send(eventFd, respondse.c_str(), respondse.length(), 0);
                            if (bytesSent < 0)
                                throw std::runtime_error("Error: send failed");
                        }
                    }
                }
            }
        }
        close(epollFd);
        deleteServers(servers);
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
    }
    return 0;
}