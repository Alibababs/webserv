#include "../main.hpp"
#include "Server.hpp"

static void checkExtension(const std::string &path)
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

static std::string createServerBlock(size_t &i, const std::string &content)
{
    i += 6;
    while (isspace(content[i]))
        i++;
    if (content[i] != '{')
        throw std::invalid_argument("Error in configuration file: missing \"{\" on the start of a server block");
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

Server *createServer(const std::string &block)
{
    std::string root = "";
}

void parsing(const std::string &path)
{
    checkExtension(path);
    std::string content = getContent(path);
    content = removeComment(content);
    checkBrackets(content);

    for (size_t i = 0; i < content.size(); i++)
    {
        while(isspace(content[i]))
           i++;
        std::string block = createServerBlock(i, content);
    }
}

