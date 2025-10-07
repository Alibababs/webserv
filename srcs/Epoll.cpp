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

bool Epoll::add(int fd, uint32_t events)
{
    struct epoll_event event;
    event.data.fd = fd;
    event.events = events;
    if (epoll_ctl(_fd, EPOLL_CTL_ADD, fd, &event) < 0)
    {
        std::cerr << "Error: epoll_ctl ADD failed for fd " << fd
                  << "(" << strerror(errno) << ")" << std::endl;
        return false;
    }
    return true;
}

bool Epoll::remove(int fd)
{
    if (epoll_ctl(_fd, EPOLL_CTL_DEL, fd, NULL) < 0)
    {
        if (errno != EBADF)
            std::cerr << "Error: epoll_ctl DEL failed for fd " << fd
                      << "(" << strerror(errno) << ")" << std::endl;
        return false;
    }
    return true;
}

int Epoll::wait(struct epoll_event *events, int maxEvents, int timeout)
{
    int n = epoll_wait(_fd, events, maxEvents, timeout);
    if (n < 0 && !sigintSignal)
    {
        if (errno != EINTR)
            std::cerr << "Error: epoll_wait failed "
                      << "(" << strerror(errno) << ")" << std::endl;
        return -1;
    }
    return n;
}

bool Epoll::modify(int fd, uint32_t events)
{
    struct epoll_event event;
    event.data.fd = fd;
    event.events = events;
    if (epoll_ctl(_fd, EPOLL_CTL_MOD, fd, &event) < 0)
    {
        std::cerr << "Error: epoll_ctl MOD failed for fd " << fd
                  << "(" << strerror(errno) << ")" << std::endl;
        return false;
    }
    return true;
}
