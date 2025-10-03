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

    	void add(int fd, uint32_t events);
    	void remove(int fd);
    	int wait(struct epoll_event *events, int maxEvents, int timeout = -1);
};

#endif