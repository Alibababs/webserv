#include "Server.hpp"

Server::Server()
{
	_root = "";
	_host = "";
	_client_max_body_size = 0;
}
 
Server::~Server()
{
    for (size_t i = 0; i < _locations.size(); i++)
        delete _locations[i];
}

//Setter
void Server::setRoot(const std::string &root) { _root = root; }
void Server::setHost(const std::string &host) { _host = host; }
void Server::setListen(unsigned int port) { _listen.push_back(port); }
void Server::setServerName(const std::string &name) { _server_names.push_back(name);}
void Server::setErrorPage(int code, const std::string &path) { _error_pages[code] = path; }
void Server::setClientMaxBodySize(size_t size) { _client_max_body_size = size; }
void Server::setLocation(Location* location) { _locations.push_back(location); }
void Server::setRedirection(const std::string& redirection) { _redirection = redirection; }

//Getter
const std::string &Server::getRoot() const { return _root; }
const std::string &Server::getHost() const { return _host; }
const std::vector<unsigned int> &Server::getListen() const { return _listen; }
const std::vector<std::string> &Server::getServerNames() const { return _server_names; }
const std::map<int, std::string> &Server::getErrorPages() const { return _error_pages; }
const std::vector<Location*> &Server::getLocations() const { return _locations; }
const std::string &Server::getRedirection() const { return _redirection; }
size_t Server::getClientMaxBodySize() const { return _client_max_body_size; }

std::ostream& operator<<(std::ostream& os, const Server& server)
{
    os << "Server {\n";

    os << "  root: " << server.getRoot() << "\n";
    os << "  host: " << server.getHost() << "\n";

    os << "  listen: ";
    for (size_t i = 0; i < server.getListen().size(); ++i)
    {
        os << server.getListen()[i];
        if (i + 1 < server.getListen().size())
            os << " ";
    }
    os << "\n";

    os << "  server_names: ";
    for (size_t i = 0; i < server.getServerNames().size(); ++i)
    {
        os << server.getServerNames()[i];
        if (i + 1 < server.getServerNames().size())
            os << " ";
    }
    os << "\n";

    os << "  redirection: " << server.getRedirection() << "\n";
    os << "  client_max_body_size: " << server.getClientMaxBodySize() << "\n";

    os << "  error_pages: ";
    for (std::map<int, std::string>::const_iterator it = server.getErrorPages().begin();
         it != server.getErrorPages().end();
         ++it)
    {
        os << "[" << it->first << "]=" << it->second << " ";
    }
    os << "\n";

    os << "  locations (" << server.getLocations().size() << "):\n";
    const std::vector<Location*> &locs = server.getLocations();

    for (size_t i = 0; i < locs.size(); ++i)
    {
        os << "    - Location[" << i << "]\n";

        if (locs[i])
        {
            os << "      path: " << locs[i]->getPath() << "\n";
            os << "      index: " << locs[i]->getIndex() << "\n";

            os << "      methods: ";
            const std::vector<std::string> &methods = locs[i]->getMethods();
            for (size_t m = 0; m < methods.size(); ++m)
            {
                os << methods[m];
                if (m + 1 < methods.size())
                    os << ", ";
            }
            os << "\n";

            os << "      redirection: ";
            const std::vector<std::string> &reds = locs[i]->getRedirections();
            for (size_t r = 0; r < reds.size(); ++r)
            {
                os << reds[r];
                if (r + 1 < reds.size())
                    os << ", ";
            }
            os << "\n";

            os << "      autoindex: ";
            if (locs[i]->getAutoindex())
                os << "on";
            else
                os << "off";
            os << "\n";
        }
    }

    os << "}\n";
    return os;
}