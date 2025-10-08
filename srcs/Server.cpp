#include "Server.hpp"

Server::Server()
{
    _root = "";
    _client_max_body_size = 0;
    _port = 80;
    _host = "localhost";
}

Server::Server(const Server &other)
{
    _root = other._root;
    _host = other._host;
    _redirections = other._redirections;
    _server_names = other._server_names;
    _error_pages = other._error_pages;
    _client_max_body_size = other._client_max_body_size;
    _port = other._port;
    _fd = other._fd;

    for (std::vector<Location *>::const_iterator it = other._locations.begin(); it != other._locations.end(); it++)
    {
        if (*it)
            _locations.push_back(new Location(**it));
        else
            _locations.push_back(NULL);
    }
}

Server::~Server()
{
    for (size_t i = 0; i < _locations.size(); i++)
        delete _locations[i];
}

// Setter
void Server::setRoot(const std::string &root) { _root = root; }
void Server::setPort(unsigned int port) { _port = port; }
void Server::setHost(const std::string &host) { _host = host; }
void Server::setServerName(const std::string &name) { _server_names.push_back(name); }
void Server::setErrorPage(int code, const std::string &path) { _error_pages[code] = path; }
void Server::setClientMaxBodySize(size_t size) { _client_max_body_size = size; }
void Server::setLocation(Location *location) { _locations.push_back(location); }
void Server::setRedirections(std::string &key, const std::string &value) { _redirections[key] = value; }

// Getter
const std::string &Server::getRoot() const { return _root; }
const std::vector<std::string> &Server::getServerNames() const { return _server_names; }
const std::map<int, std::string> &Server::getErrorPages() const { return _error_pages; }
const std::vector<Location *> &Server::getLocations() const { return _locations; }
const unsigned int &Server::getPort() const { return _port; }
const std::string &Server::getHost() const { return _host; }
size_t Server::getClientMaxBodySize() const { return _client_max_body_size; }
const std::map<std::string, std::string> &Server::getRedirections() const { return _redirections; }

// Sockets
int Server::getFd() const { return _fd; }

void Server::setNonBlocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0)
        throw std::runtime_error("Error: fcntl failed");
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0)
        throw std::runtime_error("Error: fcntl failed");
}

void Server::initSockets()
{
    _fd = socket(AF_INET, SOCK_STREAM, 0);
    if (_fd < 0)
        throw std::runtime_error("Error: socket creation failed");

    const int enable = 1;
    if (setsockopt(_fd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)) < 0)
        throw std::runtime_error("Error: setsockopt failed");

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(_port);
    address.sin_addr.s_addr = INADDR_ANY;

    if (bind(_fd, (struct sockaddr *)&address, sizeof(address)) < 0)
        throw std::runtime_error("Error: bind failed");

    if (listen(_fd, 10) < 0)
        throw std::runtime_error("Error: listen failed");

    setNonBlocking(_fd);

    std::cout << "Server listening on port " << _port << std::endl;
}

Server &Server::operator=(const Server &rhs)
{
	if (this != &rhs)
	{
		// Libérer les anciennes locations pour éviter les fuites mémoire
		for (size_t i = 0; i < _locations.size(); i++)
			delete _locations[i];
		
		_root = rhs._root;
		_host = rhs._host;
		_redirections = rhs._redirections;
		_server_names = rhs._server_names;
		_error_pages = rhs._error_pages;
		_client_max_body_size = rhs._client_max_body_size;
		_port = rhs._port;
		_fd = rhs._fd;

		_locations.clear();
		for (std::vector<Location *>::const_iterator it = rhs._locations.begin(); it != rhs._locations.end(); ++it)
		{
			if (*it)
				_locations.push_back(new Location(**it));
			else
				_locations.push_back(NULL);
		}
	}
	return (*this);
}

// std::ostream& operator<<(std::ostream& os, const Server& server)
// {
//     os << "Server {\n";

//     os << "  root: " << server.getRoot() << "\n";
//     os << "  host: " << server.getHost() << "\n";
//     os << "  port: " << server.getPort() << "\n";

//     os << "  server_names: ";
//     for (size_t i = 0; i < server.getServerNames().size(); ++i)
//     {
//         os << server.getServerNames()[i];
//         if (i + 1 < server.getServerNames().size())
//             os << " ";
//     }
//     os << "\n";

//     os << "  redirection: ";
//     for (std::map<std::string, std::string>::const_iterator it = server.getRedirections().begin(); it != server.getRedirections().end(); ++it)
//     {
//         os << "[" << it->first << "]=" << it->second << " ";
//     }
//     os << "\n";

//     os << "  client_max_body_size: " << server.getClientMaxBodySize() << "\n";

//     os << "  error_pages: ";
//     for (std::map<int, std::string>::const_iterator it = server.getErrorPages().begin();
//          it != server.getErrorPages().end();
//          ++it)
//     {
//         os << "[" << it->first << "]=" << it->second << " ";
//     }
//     os << "\n";

//     os << "  locations (" << server.getLocations().size() << "):\n";
//     const std::vector<Location*> &locs = server.getLocations();

//     for (size_t i = 0; i < locs.size(); ++i)
//     {
//         os << "    - Location[" << i << "]\n";

//         if (locs[i])
//         {
//             os << "      path: " << locs[i]->getPath() << "\n";

//             os << "      index: ";
//             const std::vector<std::string> &index = locs[i]->getIndex();
//             for (size_t i = 0; i < index.size(); ++i)
//             {
//                 os << index[i];
//                 if (i + 1 < index.size())
//                     os << ", ";
//             }
//             os << "\n";

//             os << "      methods: ";
//             const std::vector<std::string> &methods = locs[i]->getMethods();
//             for (size_t m = 0; m < methods.size(); ++m)
//             {
//                 os << methods[m];
//                 if (m + 1 < methods.size())
//                     os << ", ";
//             }
//             os << "\n";

//             os << "      redirection: ";
//             for (std::map<std::string, std::string>::const_iterator it = locs[i]->getRedirections().begin(); it != locs[i]->getRedirections().end(); ++it)
//             {
//                 os << "[" << it->first << "]=" << it->second << " ";
//             }
//             os << "\n";

//             os << "      autoindex: ";
//             if (locs[i]->getAutoindex())
//                 os << "on";
//             else
//                 os << "off";
//             os << "\n";
//         }
//     }

//     os << "}\n";
//     return os;
// }
