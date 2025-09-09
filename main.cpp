#include "main.hpp"

int main(int argc, char **argv)
{
    try 
    {
        std::vector<Server*> servers;

        if (argc == 2)
            parsing(argv[1], servers);

        for (size_t i = 0; i < servers.size(); i++)
        {
            std::cout << *(servers[i]);
            delete servers[i];
        }

    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
    }
        
}