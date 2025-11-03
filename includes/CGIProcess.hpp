#ifndef CGIPROCESS_HPP
#define CGIPROCESS_HPP

#include "main.hpp"
#include "Request.hpp"

class CGIProcess
{
	private:
		// int _pipe[2];
		char** _envp;
		std::map<std::string, std::string> _env_map;
		const Request *_request;

		void _setupEnv(void);
		void _convert_map_to_envp(void);
	public:
		CGIProcess(const Request &request);
		~CGIProcess(void);
};

#endif
