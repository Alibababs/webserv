#include "./Config/config.hpp"

int main(int argc, char **argv)
{
    if (argc == 2)
    {
        config config;
        config.parsing(argv[1]);
    }
}