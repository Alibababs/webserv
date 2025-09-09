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
	file.close();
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

static std::string createBlock(size_t &i, const std::string& content)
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

static std::string createBlock(std::istringstream& iss)
{
    std::string block = "{";
    int brackets = 1;
    std::string line;
    while (brackets > 0 && std::getline(iss, line)) 
    {
        block += "\n" + line;
        for (size_t i = 0; i < line.size(); ++i) 
        {
            if (line[i] == '{') 
                brackets++;
            else if (line[i] == '}') 
                brackets--;
        }
    }
    return block;
}

static std::string stripSemicolon(const std::string& value)
{
    if (!value.empty() && value[value.size() - 1] == ';')
        return value.substr(0, value.size() - 1);
    return value;
}

static void parseRoot(Server* server, std::istringstream& lss)
{
    std::string value;
    lss >> value;
    server->setRoot(stripSemicolon(value));
}

static void parseHost(Server* server, std::istringstream& lss)
{
    std::string value;
    lss >> value;
    server->setHost(stripSemicolon(value));
}

template <typename T>
static void parseRedirection(T* block, const std::string& rest)
{
    std::string value = rest;
    size_t start = value.find_first_not_of(" \t");
    if (start != std::string::npos)
        value = value.substr(start);
    else
        value.clear();
    block->setRedirection(stripSemicolon(value));
}

static void parseIndex(Location* location, std::istringstream& lss)
{
    std::string value;
    while (lss >> value)
        location->setIndex(stripSemicolon(value));
}

static void parseListen(Server* server, std::istringstream& lss)
{
    std::string value;
    while (lss >> value)
    {
        unsigned int port = static_cast<unsigned int>(std::atoi(stripSemicolon(value).c_str()));
        server->setListen(port);
    }
}

static void parseServerName(Server* server, std::istringstream& lss)
{
    std::string value;
    while (lss >> value)
        server->setServerName(stripSemicolon(value));
}

static void parseMethods(Location* location, std::istringstream& lss)
{
    std::string value;
    while (lss >> value)
        location->setMethod(stripSemicolon(value));
}

static void parseErrorPage(Server* server, std::istringstream& lss)
{
    int code;
    std::string path;
    lss >> code >> path;
    server->setErrorPage(code, stripSemicolon(path));
}

static void parseClientMaxBodySize(Server* server, std::istringstream& lss)
{
    std::string value;
    lss >> value;
    size_t size = static_cast<size_t>(std::atoi(stripSemicolon(value).c_str()));
    server->setClientMaxBodySize(size);
}

static void parseAutoindex(Location* location, std::istringstream& lss)
{
    std::string value;
    lss >> value;
    value = stripSemicolon(value);
    if (value == "on")
        location->setAutoindex(true);
    else if (value == "off")
        location->setAutoindex(false);
    else
        throw std::invalid_argument("Error in configuration file: autoindex must be 'on' or 'off'");
}

Location* createLocation(const std::string& block)
{
    Location* location = new Location();
    std::istringstream iss(block);
    std::string line;
    
    while (std::getline(iss, line))
    {
        size_t start = line.find_first_not_of(" \t\n\r");
        size_t end = line.find_last_not_of(" \t\n\r");
        if (start == std::string::npos || end == std::string::npos) 
            continue;
        line = line.substr(start, end - start + 1);
        if (line == "}" || line == "{") 
            continue;
        if (line[line.size() - 1] != ';')
            throw std::invalid_argument("Error in configuration file: missing ';' at end of directive: " + line);

        std::istringstream lss(line);
        std::string key; 
        lss >> key;
        if (key == "index") 
            parseIndex(location, lss);
        else if (key == "methods") 
            parseMethods(location, lss);
        else if (key == "autoindex") 
            parseAutoindex(location, lss);
        else if (key == "redirection") 
        {
            size_t afterKey = line.find(key) + key.size();
            parseRedirection(location, line.substr(afterKey));
        }
        else 
            throw std::invalid_argument("Error in configuration file: unknown directive in location block: " + key);
    }
    return location;
}

Server *createServer(const std::string& block)
{
    Server *server = new Server();
    std::istringstream iss(block);
    std::string line;
    
    while (std::getline(iss, line))
    {
        size_t start = line.find_first_not_of(" \t\n\r");
        size_t end = line.find_last_not_of(" \t\n\r");
        if (start == std::string::npos || end == std::string::npos) 
            continue;
        line = line.substr(start, end - start + 1);
        if (line == "}" || line == "{") 
            continue;
        if (line[line.size() - 1] != ';' && line.find("location") != 0)
            throw std::invalid_argument("Error in configuration file: missing ';' at end of directive: " + line);

        std::istringstream lss(line);
        std::string key; 
        lss >> key;
        if (key == "location") 
        {
            std::string path;
            lss >> path;
            Location* loc = createLocation(createBlock(iss));
            if (!path.empty())
            {
                loc->setPath(path);
                server->setLocation(loc);
            }
        }
        else if (key == "root") 
            parseRoot(server, lss);
        else if (key == "host") 
            parseHost(server, lss);
        else if (key == "listen") 
            parseListen(server, lss);
        else if (key == "server_name") 
            parseServerName(server, lss);
        else if (key == "error_page") 
            parseErrorPage(server, lss);
        else if (key == "client_max_body_size") 
            parseClientMaxBodySize(server, lss);
        else if (key == "redirection") 
        {
            size_t afterKey = line.find(key) + key.size();
            parseRedirection(server, line.substr(afterKey));
        }
        else throw std::invalid_argument("Error in configuration file: unknown directive in server block \"" + key + "\"");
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
            size_t j = i + 6;
            while (j < content.size() && isspace(content[j]))
                j++;
            if (j >= content.size() || content[j] != '{')
                throw std::invalid_argument("Error in configuration file: unexpected token between 'server' and '{'");
            servers.push_back(createServer(createBlock(i, content)));
        }
        else
            throw std::invalid_argument("Error in configuration file: expected 'server' block");
    }
}
