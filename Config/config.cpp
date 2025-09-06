#include "config.hpp"

config::config()
{
}

config::~config()
{
}

static void removeComment(std::string &line) 
{
    size_t pos = line.find('#');
    if (pos != std::string::npos)
		line.erase(pos, line.find('\n') - pos);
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
    std::string token;
    // bool inServer;
    // bool inLocation;
    while(getline(file, line))
    {
        if (line.empty())
            continue;
        removeComment(line);
        std::cout << line << std::endl;
        std::istringstream iss(line);        
        iss >> token;

    }
}


