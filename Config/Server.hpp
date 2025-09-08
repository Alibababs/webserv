#ifndef SERVER_HPP
#define SERVER_HPP

#include "../main.hpp"
#include "Location.hpp"

class Location;

class Server
{
    private:
        std::string _root;

        std::vector<unsigned int> _listen;
        std::vector<Location*> _locations;

    public:
        Server();
        ~Server();

};

#endif

