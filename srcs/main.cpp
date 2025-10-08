#include "main.hpp"
#include "WebServer.hpp"

volatile sig_atomic_t sigintSignal = 0;

static void handleSignal(int signal)
{
    if (signal == SIGINT)
    {
        std::cout << std::endl
                  << "Shutting down server..." << std::endl;
        sigintSignal = 1;
    }
}

int main(int argc, char **argv)
{
    try
    {
        std::string confFile;
        if (argc > 2)
            throw std::invalid_argument("Usage: ./webserv <config_file>");
        else if (argc == 1)
            confFile = "./default.conf";
        else
            confFile = argv[1];

        signal(SIGINT, handleSignal);

        WebServer server(confFile);
        server.run();
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
    }
    return 0;
}