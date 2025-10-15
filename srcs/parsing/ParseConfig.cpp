#include "../includes/main.hpp"
#include "../includes/Server.hpp"
#include "../includes/Location.hpp"

static void checkExtension(const std::string &path)
{
    size_t size = path.size();
    if (size <= 5 || path.substr(size - 5) != ".conf")
        throw std::invalid_argument("Error with configuration file: invalid extension");
}

static std::string getContent(const std::string &path)
{
    std::ifstream file(path.c_str());
    std::stringstream buffer;

    if (file.is_open() == false)
        throw std::invalid_argument("Error with configuration file: cannot open file");

    buffer << file.rdbuf();
    return (buffer.str());
}

static std::string removeComment(std::string &content)
{
    std::string result;
    size_t i = 0;

    while (i < content.size())
    {
        if (content[i] == '#')
        {
            while (i < content.size() && content[i] != '\n')
                i++;
        }
        else
        {
            result += content[i];
            i++;
        }
    }
    return result;
}

static void checkBrackets(const std::string &content)
{
    size_t brackets = 0;
    for (size_t i = 0; i < content.size(); i++)
    {
        if (content[i] == '{')
            brackets++;
        else if (content[i] == '}')
            brackets--;
    }
    if (brackets != 0)
        throw std::invalid_argument("Error with configuration file: unmatching brackets");
}

static std::string createBlock(const std::string &content, size_t &i)
{
    while (i < content.size() && content[i] != '{')
        i++;
    if (i >= content.size() || content[i] != '{')
        throw std::invalid_argument("Error in configuration file: missing \"{\" on the start of a block");
    size_t start = i;
    size_t brackets = 1;
    while (++i < content.size() && brackets > 0)
    {
        if (content[i] == '{')
            brackets++;
        if (content[i] == '}')
            brackets--;
    }
    if (brackets != 0)
        throw std::invalid_argument("Error in configuration file: unmatching brackets");
    return (content.substr(start, i - start));
}

static void checkSemicolon(const std::string &value)
{
    size_t i = value.size();

    while (i > 0 && isspace(value[i - 1]))
        i--;
    if (i == 0 || value[i - 1] != ';')
        throw std::invalid_argument("Error in configuration file: missing semicolon");
}

static void parseRoot(Server *server, const std::string &value)
{
    checkSemicolon(value);
    size_t i = 0;
    std::string root;
    size_t start = 0;

    while (i < value.size() && isspace(value[i]))
        i++;
    start = i;
    while (i < value.size() && !isspace(value[i]) && value[i] != ';')
        i++;
    if (start == i)
        throw std::invalid_argument("Error in configuration file: invalid argument in \"root\" directive");
    root = value.substr(start, i - start);
    while (isspace(value[i]))
        i++;
    if (value[i] != ';')
        throw std::invalid_argument("Error in configuration file: invalid number of arguments in \"root\" directive");
    if (server->getRoot().empty())
        server->setRoot(root);
    else
        throw std::invalid_argument("Error in configuration file: multiple root directive");
}

template <typename T>
static void parseRedirection(T *block, const std::string &value)
{
    checkSemicolon(value);
    size_t i = 0;
    std::string key;
    std::string val;
    size_t start;

    while (isspace(value[i]))
        i++;
    start = i;
    while (i < value.size() && !isspace(value[i]) && value[i] != ';')
        i++;
    key = value.substr(start, i - start);
    if (value[0] != '/' || key[0] != '/')
        throw std::invalid_argument("Error in configuration file: expected '/' before rediretion path: " + value);
    while (isspace(value[i]))
        i++;
    start = i;
    while (i < value.size() && !isspace(value[i]) && value[i] != ';')
        i++;
    if (start == i)
        throw std::invalid_argument("Error in configuration file: invalid argument in \"redirection\" directive");
    val = value.substr(start, i - start);
    while (isspace(value[i]))
        i++;
    if (value[i] != ';' || key.empty() || val.empty())
        throw std::invalid_argument("Error in configuration file: invalid number of arguments in \"redirection\" directive");
    block->setRedirections(key, val);
}

static void parseIndex(Location *location, const std::string &value)
{
    checkSemicolon(value);
    std::string index;
    size_t i = 0;

    if (location->getIndex().empty())
    {
        while (i < value.size() - 1)
        {
            while (isspace(value[i]))
                i++;
            size_t start = i;
            while (i < value.size() - 1 && !isspace(value[i]))
                i++;
            if (start == i)
                throw std::invalid_argument("Error in configuration file: invalid argument in \"index\" directive");
            index = value.substr(start, i - start);
            location->setIndex(index);
        }
    }
    else
        throw std::invalid_argument("Error in configuration file: multiple index directive");
}

static void parseHost(Server *server, const std::string &value)
{
    checkSemicolon(value);
    size_t i = 0;
    std::string host;
    size_t start = 0;

    while (i < value.size() && isspace(value[i]))
        i++;
    start = i;
    while (i < value.size() && !isspace(value[i]) && value[i] != ';')
        i++;
    if (start == i)
        throw std::invalid_argument("Error in configuration file: invalid argument in \"host\" directive");
    host = value.substr(start, i - start);
    while (isspace(value[i]))
        i++;
    if (value[i] != ';')
        throw std::invalid_argument("Error in configuration file: invalid number of arguments in \"host\" directive");
    if (server->getHost().empty())
        server->setHost(host);
    else
        throw std::invalid_argument("Error in configuration file: multiple host directive");
}

static void parsePort(Server *server, const std::string &value)
{
    checkSemicolon(value);
    unsigned int port;
    size_t i = 0;
    size_t start;

    while (i < value.size() && isspace(value[i]))
        i++;
    start = i;
    while (i < value.size() && !isspace(value[i]) && value[i] != ';' && isdigit(value[i]))
        i++;
    if (start == i)
        throw std::invalid_argument("Error in configuration file: invalid argument in \"port\" directive");
    port = static_cast<unsigned int>(strtol((value.substr(start, i - start)).c_str(), NULL, 10));
    if (port > 65535)
        throw std::invalid_argument("Error in configuration file: invalid argument in \"port\" directive");
    while (isspace(value[i]))
        i++;
    if (value[i] != ';')
        throw std::invalid_argument("Error in configuration file: invalid argument in \"port\" directive");
    if (server->getPort() == 0)
        server->setPort(port);
    else
        throw std::invalid_argument("Error in configuration file: multiple port directive");
}

static void parseServerName(Server *server, const std::string &value)
{
    checkSemicolon(value);
    std::string server_name;
    size_t i = 0;

    if (server->getServerNames().empty())
    {
        while (i < value.size() - 1)
        {
            while (isspace(value[i]))
                i++;
            size_t start = i;
            while (i < value.size() - 1 && !isspace(value[i]))
                i++;
            if (start == i)
                throw std::invalid_argument("Error in configuration file: invalid argument in \"server_name\" directive");
            server_name = value.substr(start, i - start);
            server->setServerName(server_name);
        }
    }
    else
        throw std::invalid_argument("Error in configuration file: multiple server_name directive");
}

static void parseMethods(Location *location, const std::string &value)
{
    checkSemicolon(value);
    std::string method;
    size_t i = 0;

    if (location->getMethods().empty())
    {
        while (i < value.size() - 1)
        {
            while (isspace(value[i]))
                i++;
            size_t start = i;
            while (i < value.size() - 1 && !isspace(value[i]))
                i++;
            if (start == i)
                throw std::invalid_argument("Error in configuration file: invalid argument in \"methods\" directive");
            method = value.substr(start, i - start);
            if (method != "GET" && method != "POST" && method != "DELETE")
                throw std::invalid_argument("Error in configuration file: invalid argument in \"methods\" directive");
            location->setMethods(method);
        }
    }
    else
        throw std::invalid_argument("Error in configuration file: multiple methods directive");
}

static void parseErrorPage(Server *server, const std::string &value)
{
    checkSemicolon(value);
    size_t i = 0;
    int key;
    std::string val;
    size_t start;

    while (i < value.size() && isspace(value[i]))
        i++;
    start = i;
    while (i < value.size() && !isspace(value[i]) && value[i] != ';' && isdigit(value[i]))
        i++;
    key = static_cast<int>(strtol((value.substr(start, i - start)).c_str(), NULL, 10));
    if (key < 300 || key > 599)
        throw std::invalid_argument("Error in configuration file: invalid argument in \"error_page\" directive");
    while (isspace(value[i]))
        i++;
    start = i;
    while (i < value.size() && !isspace(value[i]) && value[i] != ';')
        i++;
    if (start == i)
        throw std::invalid_argument("Error in configuration file: invalid argument in \"error_page\" directive");
    val = value.substr(start, i - start);
    while (isspace(value[i]))
        i++;
    if (value[i] != ';' || !key || val.empty())
        throw std::invalid_argument("Error in configuration file: invalid argument in \"error_page\" directive");
    server->setErrorPage(key, val);
}

static void parseClientMaxBodySize(Server *server, const std::string &value)
{
    checkSemicolon(value);
    size_t maxbodysize;
    size_t start;
    size_t i = 0;

    while (isspace(value[i]))
        i++;
    start = i;
    while (i < value.size() && !isspace(value[i]) && value[i] != ';' && isdigit(value[i]))
        i++;
    if (start == i)
        throw std::invalid_argument("Error in configuration file: invalid argument in \"client_max_body_size\" directive");
    maxbodysize = static_cast<size_t>(strtoll((value.substr(start, i - start)).c_str(), NULL, 10));
    while (isspace(value[i]))
        i++;
    if (value[i] != ';')
        throw std::invalid_argument("Error in configuration file: invalid argument in \"client_max_body_size\" directive");
    if (server->getClientMaxBodySize() == 0)
        server->setClientMaxBodySize(maxbodysize);
    else
        throw std::invalid_argument("Error in configuration file: multiple client_max_body_size directive");
}

static void parseAutoindex(Location *location, const std::string &value)
{
    checkSemicolon(value);
    size_t i = 0;
    size_t start = 0;
    std::string autoindex;

    while (isspace(value[i]))
        i++;
    start = i;
    while (i < value.size() && !isspace(value[i]) && value[i] != ';')
        i++;
    if (start == i)
        throw std::invalid_argument("Error in configuration file: invalid argument in \"autoindex\" directive");
    autoindex = value.substr(start, i - start);
    while (isspace(value[i]))
        i++;
    if (value[i] != ';')
        throw std::invalid_argument("Error in configuration file: invalid number of arguments in \"autoindex\" directive");
    if (autoindex == "on")
        location->setAutoindex(true);
    else if (autoindex == "off")
        location->setAutoindex(false);
    else
        throw std::invalid_argument("Error in configuration file: invalid argument in \"autoindex\" directive");
}

static void parseCgi(Server *server, const std::string &value)
{
    checkSemicolon(value);
    size_t i = 0;
    std::string key;
    std::string val;
    size_t start;

    while (i < value.size() && isspace(value[i]))
        i++;
    start = i;
    while (i < value.size() && !isspace(value[i]) && value[i] != ';')
        i++;
    key = value.substr(start, i - start);
    if (key[0] != '.')
        throw std::invalid_argument("Error in configuration file: invalid argument in \"cgi_handler\" directive");
    while (isspace(value[i]))
        i++;
    start = i;
    while (i < value.size() && !isspace(value[i]) && value[i] != ';')
        i++;
    if (start == i)
        throw std::invalid_argument("Error in configuration file: invalid argument in \"cgi_handler\" directive");
    val = value.substr(start, i - start);
    while (isspace(value[i]))
        i++;
    if (value[i] != ';' || key.empty() || val.empty())
        throw std::invalid_argument("Error in configuration file: invalid argument in \"cgi_handler\" directive");
    if (server->getCgi().empty())
        server->setCgi(key, val);
    else
        throw std::invalid_argument("Error in configuration file: multiple cgi_handler directive");
}

static void checkRequirements(const Server *server)
{
    if (server->getHost().empty())
        throw std::invalid_argument("Error in configuration file: expected host directive");
    if (server->getPort() == 0)
        throw std::invalid_argument("Error in configuration file: expected port directive");
    if (server->getClientMaxBodySize() == 0)
        throw std::invalid_argument("Error in configuration file: expected client_max_body_size directive");
    if (server->getRoot().empty())
        throw std::invalid_argument("Error in configuration file: expected root directive");
    if (server->getLocations().empty())
        throw std::invalid_argument("Error in configuration file: expected location block");

    int flag = 0;
    const std::vector<Location *> &location = server->getLocations();
    for (size_t i = 0; i < location.size(); i++)
    {
        if (location[i]->getMethods().empty())
            throw std::invalid_argument("Error in configuration file: expected methods directive in location block");
        if (location[i]->getPath() == "/")
            flag = 1;
    }
    if (flag != 1)
        throw std::invalid_argument("Error in configuration file: expected \"location /\" block");
}

Location *createLocation(const std::string &block)
{
    Location *location = new Location();
    try
    {
        size_t i = 0;
        while (i < block.size())
        {
            while (i < block.size() && isspace(block[i]))
                i++;
            if (block[i] == '}' || block[i] == '{')
            {
                i++;
                continue;
            }
            size_t start = i;
            while (i < block.size() && block[i] != '\n')
                i++;
            std::string line = block.substr(start, i - start);
            if (block[i] == ';')
                i++;
            size_t directiveEnd = line.find_first_of(" \t");
            std::string key = line.substr(0, directiveEnd);
            std::string value = line.substr(directiveEnd + 1);
            if (key == "index")
                parseIndex(location, value);
            else if (key == "methods")
                parseMethods(location, value);
            else if (key == "autoindex")
                parseAutoindex(location, value);
            else if (key == "redirection")
                parseRedirection(location, value);
            else
                throw std::invalid_argument("Error in configuration file: unknown directive in location block: \"" + key + "\"");
        }
        return location;
    }
    catch (...)
    {
        delete location;
        throw;
    }
}

Server *createServer(const std::string &block)
{
    Server *server = new Server();
    try
    {
        size_t i = 0;
        while (i < block.size())
        {
            while (i < block.size() && isspace(block[i]))
                i++;
            if (block[i] == '}' || block[i] == '{')
            {
                i++;
                continue;
            }
            if (block.compare(i, 8, "location") == 0)
            {
                i += 8;
                while (i < block.size() && isspace(block[i]))
                    i++;
                size_t start = i;
                while (i < block.size() && !isspace(block[i]) && block[i] != '{')
                    i++;
                if (start == i)
                    throw std::invalid_argument("Error in configuration file: invalid argument in \"location\" directive");
                while (i < block.size() && isspace(block[i]))
                    i++;
                if (i >= block.size() || block[i] != '{')
                    throw std::invalid_argument("Error in configuration file: expected '{' after location path");
                std::string path = block.substr(start, i - start - 1);
                if (path[0] != '/')
                    throw std::invalid_argument("Error in configuration file: expected '/' before location path: " + path);
                Location *loc = createLocation(createBlock(block, i));
                loc->setPath(path);
                server->setLocation(loc);
                continue;
            }
            size_t start = i;
            while (i < block.size() && block[i] != '\n')
                i++;
            std::string line = block.substr(start, i - start);
            if (block[i] == ';')
                i++;
            size_t directiveEnd = line.find_first_of(" \t");
            std::string key = line.substr(0, directiveEnd);
            std::string value = line.substr(directiveEnd + 1);
            if (key == "root")
                parseRoot(server, value);
            else if (key == "port")
                parsePort(server, value);
            else if (key == "host")
                parseHost(server, value);
            else if (key == "server_name")
                parseServerName(server, value);
            else if (key == "error_page")
                parseErrorPage(server, value);
            else if (key == "client_max_body_size")
                parseClientMaxBodySize(server, value);
            else if (key == "redirection")
                parseRedirection(server, value);
            else if (key == "cgi_handler")
                parseCgi(server, value);
            else
                throw std::invalid_argument("Error in configuration file: unknown directive in server block: \"" + key + "\"");
        }
        checkRequirements(server);
        return server;
    }
    catch (...)
    {
        delete server;
        throw;
    }
}

void parsing(const std::string &path, std::vector<Server *> &servers)
{
    checkExtension(path);
    std::string content = getContent(path);
    content = removeComment(content);
    checkBrackets(content);

    try
    {

        size_t i = 0;
        while (i < content.size())
        {
            while (i < content.size() && isspace(content[i]))
                i++;
            if (i >= content.size())
                break;
            if (content.compare(i, 6, "server") == 0)
            {
                i += 6;
                size_t j = i;
                while (j < content.size() && isspace(content[j]))
                    j++;
                if (j >= content.size() || content[j] != '{')
                    throw std::invalid_argument("Error in configuration file: expected '{' after 'server'");
                servers.push_back(createServer(createBlock(content, i)));
            }
            else
                throw std::invalid_argument("Error in configuration file: expected 'server' block");
        }
    }
    catch (...)
    {
        for (size_t i = 0; i < servers.size(); i++)
            delete servers[i];
        throw;
    }
}
