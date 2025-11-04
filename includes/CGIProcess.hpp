#ifndef CGIPROCESS_HPP
#define CGIPROCESS_HPP

#include "main.hpp"
#include "Request.hpp"
#include "Epoll.hpp"
#include "Server.hpp"

class CGIProcess
{
private:
	int _pipe_to_cgi[2];
	int _pipe_from_cgi[2];
	int _pid;
	char **_envp;
	char **_args;
	std::map<std::string, std::string> _env_map;
	const Request *_request;
	std::string _output;
	bool _success;
	bool _started;
	bool _finished;

	void _setupEnv(void);
	void _convert_map_to_envp(void);
	void _make_args(void);
	void _startProcess(void);
	std::string _getWorkingDirectory(void);

public:
	CGIProcess(const Request &request);
	~CGIProcess(void);

	void start(void);
	bool readOutput(void);
	bool isFinished(void) const;
	int getReadFd(void) const;
	int getPid(void) const;

	const std::string &getOutput(void) const;
	bool getSuccess(void) const;
};

#endif
