#include "../includes/CGIProcess.hpp"

CGIProcess::CGIProcess(const Request &request) : _request(&request)
{
	try {
		_setupEnv();
		std::cout << "THIS IS A CGI REQUEST" << std::endl;
		_convert_map_to_envp();
		_make_args();
		// _exec();
	}
	catch (std::exception &e) {
		std::cout << e.what() << std::endl;
	}
}

CGIProcess::~CGIProcess(void)
{
}

const int *CGIProcess::get_pipe_to(void) const { return (_pipe_to_cgi); }
const int *CGIProcess::get_pipe_from(void) const { return (_pipe_from_cgi); }

// void CGIProcess::_exec(void)
// {
// 	if (pipe(_pipe_to_cgi) != 0)
// 		throw std::runtime_error("Failed to create pipe.");
// 	Server::setNonBlocking(_pipe_to_cgi[0]);
// 	Server::setNonBlocking(_pipe_to_cgi[1]);

// 	if (pipe(_pipe_from_cgi) != 0)
// 	{
// 		close(_pipe_to_cgi[0]);
// 		close(_pipe_to_cgi[1]);
// 		throw std::runtime_error("Failed to create pipe.");
// 	}
// 	Server::setNonBlocking(_pipe_from_cgi[0]);
// 	Server::setNonBlocking(_pipe_from_cgi[1]);

// 	_pid = fork();
// 	if (_pid == -1)
// 		throw std::runtime_error("Failed to fork.");
// 	else if (_pid == 0)
// 	{
// 		close(_pipe_to_cgi[1]);
// 		dup2(_pipe_to_cgi[0], STDIN_FILENO);
// 		close(_pipe_to_cgi[0]);
// 		close(_pipe_from_cgi[0]);
// 		dup2(_pipe_from_cgi[1], STDOUT_FILENO);
// 		close(_pipe_from_cgi[1]);

// 		if (execve(_args[0], _args, _envp) == -1)
// 			throw std::runtime_error("execve failed.");
// 	}
// 	else if (_pid > 0)
// 	{
// 		close(_pipe_to_cgi[0]);
// 		close(_pipe_from_cgi[1]);
// 	}

// 	int nb_read = -1;
// 	char buf[BUFFER_SIZE + 1];
// 	while (nb_read != 0)
// 	{
// 		nb_read = read(_pipe_from_cgi[0], buf, BUFFER_SIZE);
// 		buf[nb_read] = '\0';
// 		std::cout << "Content: " << buf << std::endl;
// 	}
// }

void CGIProcess::_make_args(void)
{
	std::map<std::string, std::string> cgi_handler = _request->getServer()->getCgi();
	std::map<std::string, std::string>::iterator it = cgi_handler.begin();
	std::string interpreter = it->second;

	std::cout << "Interpreter is: [" << interpreter << "]" << std::endl;
	std::cout << "Path of script is: [" << _request->getPath() << "]" << std::endl;

	char **args = (char**)malloc(sizeof(char*) * 3);
	if (!args)
		throw std::runtime_error("Failed to allocate memory using malloc.");
	args[0] = strdup(interpreter.c_str());
	args[1] = strdup(_request->getPath().c_str());
	args[2] = NULL;

	_args = args;

	// int i = 0;
	// while (args[i])
	// {
	// 	std::cout << "ARGS[" << i << "]: " << args[i] << std::endl;
	// 	i++;
	// }
}

void CGIProcess::_convert_map_to_envp(void)
{
	int	size = _env_map.size();
	char **env_char = (char**)malloc(sizeof(char*) * size + 1);
	if (!env_char)
		throw std::runtime_error("Failed to allocate memory using malloc.");
	std::string temp;

	int i = 0;
	for (std::map<std::string, std::string>::iterator it = _env_map.begin(); it != _env_map.end(); it++)
	{
		temp = it->first + '=' + it->second;
		env_char[i] = strdup(temp.c_str());
		i++;
	}
	env_char[i] = NULL;

	_envp = env_char;

	// i = 0;
	// while (_envp[i++])
	// {
	// 	std::cout << "ENV[" << i << "]: " << _envp[i] << std::endl;
	// }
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

	//(2) --> Essential CGI env variables
	env_map.insert(std::make_pair("GATEWAY_INTERFACE", "CGI/1.1"));
	env_map.insert(std::make_pair("SERVER_PROTOCOL", "HTTP/1.1"));
	env_map.insert(std::make_pair("REQUEST_METHOD", _request->getMethod()));
	env_map.insert(std::make_pair("SERVER_NAME", _request->getServer()->getHost()));

	std::stringstream stream;
	std::string port;
	stream << _request->getServer()->getPort();
	stream >> port;
	env_map.insert(std::make_pair("SERVER_PORT", port));


	std::string path = _request->getPath();
	std::cout << "PATH: " << path << std::endl;

	std::string path_uri = path.substr(_request->getServer()->getRoot().length(), path.length());
	env_map.insert(std::make_pair("REQUEST_URI", path_uri));


	std::map<std::string, std::string> cgi_conf = _request->getServer()->getCgi();
	std::map<std::string, std::string>::iterator it = cgi_conf.begin();
	std::string path_name = path_uri.substr(0, path_uri.find(it->first) + it->first.length());
	env_map.insert(std::make_pair("SCRIPT_NAME", path_name));

	std::string path_absol = path.substr(1, path.length());
	env_map.insert(std::make_pair("SCRIPT_FILENAME", path_absol));

	_env_map = env_map;

	// std::cout << "ENV_MAP: " << std::endl;
	// for (std::map<std::string, std::string>::iterator it2 = env_map.begin(); it2 != env_map.end(); it2++)
	// {
	// 	std::cout << "Key: [" << it2->first << "] Value: [" << it2->second << "]" << std::endl;
	// }
}
