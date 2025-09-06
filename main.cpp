#include "./Config/config.hpp"

int main(int argc, char **argv)
{
    try 
    {
        if (argc == 2)
        {
            config config;
            config.parsing(argv[1]);
        }
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
    }
        
}