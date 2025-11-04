#include "../includes/CGIProcess.hpp"

CGIProcess::CGIProcess(const Request &request) : _request(&request), _success(false), _started(false), _finished(false)
{
	_envp = NULL;
	_args = NULL;
	_pipe_to_cgi[0] = -1;
	_pipe_to_cgi[1] = -1;
	_pipe_from_cgi[0] = -1;
	_pipe_from_cgi[1] = -1;
	_pid = -1;

	try 
	{
		std::cout << "THIS IS A CGI REQUEST" << std::endl;
		_setupEnv();
		_convert_map_to_envp();
		_make_args();
	}
	catch (std::exception &e)
	{
		std::cout << "CGI Error: " << e.what() << std::endl;
		_output = "";
		_success = false;
	}
}

CGIProcess::~CGIProcess(void)
{
	if (_envp)
	{
		for (int i = 0; _envp[i] != NULL; i++)
			free(_envp[i]);
		free(_envp);
		_envp = NULL;
	}

	if (_args)
	{
		for (int i = 0; _args[i] != NULL; i++)
			free(_args[i]);
		free(_args);
		_args = NULL;
	}

	if (_pipe_to_cgi[0] != -1)
		close(_pipe_to_cgi[0]);
	if (_pipe_to_cgi[1] != -1)
		close(_pipe_to_cgi[1]);
	if (_pipe_from_cgi[0] != -1)
		close(_pipe_from_cgi[0]);
	if (_pipe_from_cgi[1] != -1)
		close(_pipe_from_cgi[1]);
}

const std::string &CGIProcess::getOutput(void) const { return (_output); }
bool CGIProcess::getSuccess(void) const { return (_success); }
bool CGIProcess::isFinished(void) const { return (_finished); }
int CGIProcess::getReadFd(void) const { return (_pipe_from_cgi[0]); }
int CGIProcess::getPid(void) const { return (_pid); }

void CGIProcess::start(void)
{
	if (_started)
		return;
	
	_started = true;
	_startProcess();
}

void CGIProcess::_startProcess(void)
{
	if (pipe(_pipe_to_cgi) != 0)
		throw std::runtime_error("Failed to create input pipe.");

	if (pipe(_pipe_from_cgi) != 0)
	{
		close(_pipe_to_cgi[0]);
		close(_pipe_to_cgi[1]);
		throw std::runtime_error("Failed to create output pipe.");
	}

	_pid = fork();
	if (_pid == -1)
	{
		close(_pipe_to_cgi[0]);
		close(_pipe_to_cgi[1]);
		close(_pipe_from_cgi[0]);
		close(_pipe_from_cgi[1]);
		throw std::runtime_error("Failed to fork.");
	}
	else if (_pid == 0)
	{
		close(_pipe_to_cgi[1]);
		dup2(_pipe_to_cgi[0], STDIN_FILENO);
		close(_pipe_to_cgi[0]);

		close(_pipe_from_cgi[0]);
		dup2(_pipe_from_cgi[1], STDOUT_FILENO);
		close(_pipe_from_cgi[1]);

		std::string working_dir = _getWorkingDirectory();
		if (!working_dir.empty())
		{
			if (chdir(working_dir.c_str()) == -1)
			{
				std::cerr << "Failed to change directory to: " << working_dir << std::endl;
				exit(1);
			}
		}

		execve(_args[0], _args, _envp);
		std::cerr << "execve failed for: " << _args[0] << std::endl;
		throw std::runtime_error("Failed to execute CGI script.");
	}
	else
	{
		close(_pipe_to_cgi[0]);
		close(_pipe_from_cgi[1]);

		Server::setNonBlocking(_pipe_to_cgi[1]);
		Server::setNonBlocking(_pipe_from_cgi[0]);

		std::string body = _request->getBody();
		if (!body.empty())
		{
			size_t total_written = 0;
			while (total_written < body.size())
			{
				ssize_t written = write(_pipe_to_cgi[1], 
										body.c_str() + total_written, 
										body.size() - total_written);
				if (written > 0)
					total_written += written;
				else if (written == -1)
					continue;
				else if (written == 0)
					break;
			}
		}
		
		close(_pipe_to_cgi[1]);
		_pipe_to_cgi[1] = -1;

		std::cout << "CGI process started (PID: " << _pid << ")" << std::endl;
	}
}

bool CGIProcess::readOutput(void)
{
	if (_finished)
		return true;

	int status;
	pid_t result = waitpid(_pid, &status, WNOHANG);
	if (result > 0)
	{
		if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
		{
			std::cout << "CGI process terminated successfully" << std::endl;
			_success = true;
		}
		else
			std::cout << "CGI process terminated with errors" << std::endl;
		_finished = true;
	}

	char buf[BUFFER_SIZE + 1];
	ssize_t nb_read = read(_pipe_from_cgi[0], buf, BUFFER_SIZE);
	
	if (nb_read > 0)
	{
		buf[nb_read] = '\0';
		_output.append(buf, nb_read);
		return false;
	}
	else if (nb_read == 0)
	{
		_finished = true;
		_success = true;
		return true;
	}
	else
		return false;

	return _finished;
}

void CGIProcess::_make_args(void)
{
	std::map<std::string, std::string> cgi_handler = _request->getServer()->getCgi();
	std::map<std::string, std::string>::iterator it = cgi_handler.begin();
	std::string interpreter = it->second;

	std::cout << "Interpreter is: [" << interpreter << "]" << std::endl;
	std::cout << "Path of script is: [" << _request->getPath() << "]" << std::endl;

	std::string script_path = _request->getPath();
	size_t last_slash = script_path.find_last_of('/');
	std::string script_name;
	if (last_slash != std::string::npos)
		script_name = script_path.substr(last_slash + 1);
	else
		script_name = script_path;

	char **args = (char**)malloc(sizeof(char*) * 3);
	if (!args)
		throw std::runtime_error("Failed to allocate memory using malloc.");
	
	args[0] = strdup(interpreter.c_str());
	if (!args[0])
	{
		free(args);
		throw std::runtime_error("Failed to duplicate interpreter string.");
	}
	
	args[1] = strdup(script_name.c_str());
	if (!args[1])
	{
		free(args[0]);
		free(args);
		throw std::runtime_error("Failed to duplicate script path string.");
	}
	
	args[2] = NULL;

	_args = args;
}

void CGIProcess::_convert_map_to_envp(void)
{
	int	size = _env_map.size();
	char **env_char = (char**)malloc(sizeof(char*) * (size + 1));
	if (!env_char)
		throw std::runtime_error("Failed to allocate memory using malloc.");

	std::string temp;
	int i = 0;
	for (std::map<std::string, std::string>::iterator it = _env_map.begin(); it != _env_map.end(); it++)
	{
		temp = it->first + '=' + it->second;
		env_char[i] = strdup(temp.c_str());
		if (!env_char[i])
		{
			for (int j = 0; j < i; j++)
				free(env_char[j]);
			free(env_char);
			throw std::runtime_error("Failed to duplicate string.");
		}
		i++;
	}
	env_char[i] = NULL;

	_envp = env_char;
}

void CGIProcess::_setupEnv(void)
{
	//Setting up ENV for CGI
	//(1) --> Headers
	std::map<std::string, std::string> headers_map = _request->getHeaders();
	std::map<std::string, std::string> env_map;

	std::string key;
	std::string value;

	for (std::map<std::string, std::string>::iterator it = headers_map.begin(); it != headers_map.end(); it++)
	{
		key = "HTTP_";
		value = it->second;
		for (size_t i = 0; i < it->first.length(); i++)
		{
			if (isalpha(it->first[i]) && islower(it->first[i]))
				key += (it->first[i] - 32);
			else if (it->first[i] == '-')
				key += '_';
			else
				key += (it->first[i]);
		}
		env_map.insert(std::make_pair(key, value));
	}

	env_map["GATEWAY_INTERFACE"] = "CGI/1.1";
	env_map["SERVER_PROTOCOL"] = "HTTP/1.1";
	env_map["REQUEST_METHOD"] = _request->getMethod();
	env_map["SERVER_NAME"] = _request->getServer()->getHost();

	std::stringstream port_stream;
	port_stream << _request->getServer()->getPort();
	env_map["SERVER_PORT"] = port_stream.str();

	std::string path = _request->getPath();
	std::string root = _request->getServer()->getRoot();
	std::string path_uri = (path.find(root) == 0) ? path.substr(root.length()) : path;
	
	env_map["REQUEST_URI"] = path_uri;
	env_map["SCRIPT_NAME"] = path_uri;
	env_map["SCRIPT_FILENAME"] = path;
	env_map["PATH_INFO"] = "";
	env_map["PATH_TRANSLATED"] = "";
	env_map["QUERY_STRING"] = "";

	std::map<std::string, std::string> headers = _request->getHeaders();
	if (headers.find("content-type") != headers.end())
		env_map["CONTENT_TYPE"] = headers["content-type"];
	if (headers.find("content-length") != headers.end())
		env_map["CONTENT_LENGTH"] = headers["content-length"];

	_env_map = env_map;
}

std::string CGIProcess::_getWorkingDirectory(void)
{
	std::string script_path = _request->getPath();
	size_t last_slash = script_path.find_last_of('/');
	
	if (last_slash != std::string::npos)
	{
		std::string dir = script_path.substr(0, last_slash);
		if (!dir.empty())
			return dir;
	}
	
	return "";
}
