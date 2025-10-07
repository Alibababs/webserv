#ifndef EPOLL_HPP
#define EPOLL_HPP

#include "main.hpp"

class Epoll
{
private:
	int _fd;

public:
	Epoll();
	~Epoll();

	int getFd() const;

	bool add(int fd, uint32_t events);
	bool remove(int fd);
	bool modify(int fd, uint32_t events);
	int wait(struct epoll_event *events, int maxEvents, int timeout = TIMEOUT);
};

#endif