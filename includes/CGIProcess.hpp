#ifndef CGIPROCESS_HPP
#define CGIPROCESS_HPP

#include "main.hpp"
#include "Request.hpp"

class CGIProcess
{
	private:
		int _pipe_to_cgi[2];
		int _pipe_from_cgi[2];
		int _pid;
		char** _envp;
		char** _args;
		std::map<std::string, std::string> _env_map;
		const Request *_request;

		void _setupEnv(void);
		void _convert_map_to_envp(void);
		void _make_args(void);
		void _exec(void);
	public:
		CGIProcess(const Request &request);
		~CGIProcess(void);

		const int *get_pipe_to(void) const;
		const int *get_pipe_from(void) const;
};

#endif
