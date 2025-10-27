#ifndef CGIPROCESS_HPP
#define CGIPROCESS_HPP

#include "main.hpp"
#include "Request.hpp"

class CGIProcess
{
	private:
		// int _pipe[2];
		// char** _envp;
		const Request *_request;

		void _setupEnv(void);
	public:
		CGIProcess(const Request &request);
		~CGIProcess(void);
};

#endif
