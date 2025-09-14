#include "Epoll.hpp"

Epoll::Epoll() 
{
    _fd = epoll_create1(0);
    if (_fd < 0)
        throw std::runtime_error("Error: epoll_create1 failed");
}

Epoll::~Epoll() 
{
    if (_fd >= 0)
        close(_fd);
}

int Epoll::getFd() const { return _fd; }

void Epoll::add(int fd, uint32_t events) 
{
    struct epoll_event event;
    event.data.fd = fd;
    event.events = events;
    if (epoll_ctl(_fd, EPOLL_CTL_ADD, fd, &event) < 0)
        throw std::runtime_error("Error: epoll_ctl failed");
}

void Epoll::remove(int fd) 
{
    if (epoll_ctl(_fd, EPOLL_CTL_DEL, fd, NULL) < 0)
        throw std::runtime_error("Error: epoll_ctl failed");
}

int Epoll::wait(struct epoll_event *events, int maxEvents, int timeout) 
{
    int n = epoll_wait(_fd, events, maxEvents, timeout);
    if (n < 0 && !sigintSignal)
        throw std::runtime_error("Error: epoll_wait failed");
    return n;
}
