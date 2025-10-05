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
        if (argc != 2)
            throw std::invalid_argument("Usage: ./webserv <config_file>");

        signal(SIGINT, handleSignal);

        WebServer server(argv[1]);
        server.run();
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
    }
    return 0;
}