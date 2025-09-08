#include "config.hpp"

config::config()
{
}

config::~config()
{
}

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


void config::parsing(const std::string &path)
{
    checkExtension(path);
    std::string content = getContent(path);
    content = removeComment(content);
    checkBrackets(content);



    std::cout << content << std::endl;
}

