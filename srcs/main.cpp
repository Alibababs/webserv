#include "main.hpp"

int main(int argc, char **argv)
{
    try 
    {
        if (argc == 2)
        {
            std::vector<Server*> servers;

            parsing(argv[1], servers);

            // for (size_t i = 0; i < servers.size(); i++)
            // {
            //     servers[i]->initSockets();
            // }

            servers[0]->initSockets();

            for (size_t i = 0; i < servers.size(); i++)
            {
                // std::cout << *(servers[i]);
                delete servers[i];
            }
        }
        else
        {
             throw std::invalid_argument("Error: invalid number of arguments");
        }
             
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
    }
        
}