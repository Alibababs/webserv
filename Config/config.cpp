#include "config.hpp"

config::config()
{
}

config::~config()
{
}

static void removeCommentAndSpace(std::string &line) 
{
    size_t pos = line.find('#');
    if (pos != std::string::npos)
		line.erase(pos, line.find('\n') - pos);

    line.erase(0, line.find_first_not_of(" \t\n\r"));
    line.erase(line.find_last_not_of(" \t\n\r") + 1);
}

void config::parsing(const std::string &path)
{
    std::ifstream file(path.c_str());
    if (!file.is_open())
    {
        perror("Cannot open configuration file");
        exit(1);
    }

    std::string line;
    size_t pos = 0;
    bool inServer = false;
    bool inLocation = false;
    while(getline(file, line))
    {
        if (line.empty())
            continue;
        removeCommentAndSpace(line);
        pos = line.find("server");
        if (pos != std::string::npos)
        {
            if (inServer)
                throw std::invalid_argument("Error: server in server");
            inServer = true;
            size_t i = pos + 6;
            while (i < line.length() && std::isspace(line[i]))
                i++;
            if (i >= line.length() || line[i] != '{')
                throw std::invalid_argument("Syntax error: " + line);
            while (++i < line.length())
                if (!std::isspace(line[i]))
                    throw std::invalid_argument("Syntax error: " + line);
        }
        pos = line.find("location");
        if (pos != std::string::npos)
        {
            if (inLocation)
                throw std::invalid_argument("Error: server in server");
            inLocation = true;
        }
        pos = line.find("}");
        if (pos != std::string::npos)
        {
            if (!inServer || !inLocation)
                throw std::invalid_argument("Syntax error: " + line);
            if (inServer && !inLocation)
                inServer = false;
            if (inLocation)
                inLocation = false;
        }

        std::cout << line << std::endl;
        

    }
}
