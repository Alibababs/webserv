#include "../main.hpp"
#include "Server.hpp"
#include "Location.hpp"

static void checkExtension(const std::string& path)
{
    size_t size = path.size();
    if (size <= 5 || path.substr(size - 5) != ".conf")
        throw std::invalid_argument("Error with configuration file: bad extension");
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

static std::string removeComment(std::string& content)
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

static void checkBrackets(const std::string& content)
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

static std::string createBlock(const std::string& content, size_t& i)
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

static std::string stripSemicolon(const std::string& value)
{
    if (!value.empty() && value[value.size() - 1] == ';')
        return value.substr(0, value.size() - 1);
    return value;
}

static void checkSemicolon(const std::string& value)
{
    size_t i = value.size() - 1;
    
    if (value[i] != ';')
        throw std::invalid_argument("Error in configuration file: missing ';'");
}

static void parseRoot(Server* server, const std::string& value)
{
    checkSemicolon(value);
    size_t i = 0;
    std::string root;
    size_t start = 0;

	while (isspace(value[i]))
		i++;
	start = i;
	while (i < value.size() && !isspace(value[i]) && value[i] != ';')
        i++;
    root = value.substr(start, i - start);
    while (isspace(value[i]))
        i++;
    if (value[i] != ';')
        throw std::invalid_argument("Error in configuration file: invalid number of arguments in \"root\" directive");
    server->setRoot(root);
}

template <typename T>
static void parseRedirection(T* block, const std::string& value)
{
    checkSemicolon(value);
    std::string redirection;
    size_t i = 0;

	while (i < value.size() - 1)
	{
        while (isspace(value[i]))
		    i++;
		size_t start = i;
		while (i < value.size() - 1)
			i++;
        while (isspace(value[i]))
            i--;
		redirection = value.substr(start, i - start);
		block->setRedirection(redirection);
	}
}

static void parseIndex(Location* location, const std::string& value)
{
    std::istringstream iss(value);
    std::string index;
    while (iss >> index)
        location->setIndex(stripSemicolon(index));
}

static void parseListen(Server* server, const std::string& value)
{
    checkSemicolon(value);
    unsigned int port;
    size_t i = 0;
    size_t start;

	while (isspace(value[i]))
		i++;
	start = i;
	while (i < value.size() && !isspace(value[i]) && value[i] != ';')
        i++;
	port = static_cast<unsigned int>(strtol((value.substr(start, i - start)).c_str(), NULL, 10));
	if (port > 65535)
		throw std::invalid_argument("Error in configuration file: bad listen");
    while (isspace(value[i]))
        i++;
    if (value[i] != ';')
        throw std::invalid_argument("Error in configuration file: invalid number of arguments in \"listen\" directive");
    server->setListen(port);
}

static void parseServerName(Server* server, const std::string& value)
{
    checkSemicolon(value);
    std::string server_name;
    size_t i = 0;

	while (i < value.size() - 1)
	{
        while (isspace(value[i]))
		    i++;
		size_t start = i;
		while (i < value.size() - 1 && !isspace(value[i]))
			i++;
		server_name = value.substr(start, i - start);
		server->setServerName(server_name);
	}
}

static void parseMethods(Location* location, const std::string& value)
{
    std::istringstream iss(value);
    std::string method;
    while (iss >> method)
        location->setMethod(stripSemicolon(method));
}

static void parseErrorPage(Server* server, const std::string& value)
{
    std::istringstream iss(value);
    int code;
    std::string path;
    iss >> code >> path;
    server->setErrorPage(code, stripSemicolon(path));
}

static void parseClientMaxBodySize(Server* server, const std::string& value)
{
    size_t size = static_cast<size_t>(std::atoi(stripSemicolon(value).c_str()));
    server->setClientMaxBodySize(size);
}

static void parseAutoindex(Location* location, const std::string& value)
{
    std::string val = stripSemicolon(value);
    if (val == "on")
        location->setAutoindex(true);
    else if (val == "off")
        location->setAutoindex(false);
    else
        throw std::invalid_argument("Error in configuration file: autoindex must be 'on' or 'off'");
}

Location* createLocation(const std::string& block)
{
    Location* location = new Location();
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
            throw std::invalid_argument("Error in configuration file: unknown directive in location block: " + key);
    }
    return location;
}

Server* createServer(const std::string& block)
{
    Server* server = new Server();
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
            std::string path = block.substr(start, i - start);
            Location* loc = createLocation(createBlock(block, i));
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
        else if (key == "listen")
            parseListen(server, value);
        else if (key == "server_name")
            parseServerName(server, value);
        else if (key == "error_page")
            parseErrorPage(server, value);
        else if (key == "client_max_body_size")
            parseClientMaxBodySize(server, value);
        else if (key == "redirection")
            parseRedirection(server, value);
        else
            throw std::invalid_argument("Error in configuration file: unknown directive in server block \"" + key + "\"");
    }
    return server;
}

void parsing(const std::string& path, std::vector<Server*>& servers)
{
    checkExtension(path);
    std::string content = getContent(path);
    content = removeComment(content);
    checkBrackets(content);

    for (size_t i = 0; i < content.size(); )
    {
        while (i < content.size() && isspace(content[i]))
            i++;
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
