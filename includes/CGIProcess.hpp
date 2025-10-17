#ifndef CGIPROCESS_HPP
#define CGIPROCESS_HPP

#include "main.hpp"
#include "Epoll.hpp"
#include "Server.hpp"
#include "Request.hpp"
#include "Response.hpp"

class CGIProcess
{
	private:
		// int _pipe[2];
		// char** _envp;
		const Request *_request;
	public:
		CGIProcess(const Request &request);
		~CGIProcess(void);
};

#endif
