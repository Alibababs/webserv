#ifndef SERVER_HPP
#define SERVER_HPP

#include "main.hpp"
#include "Location.hpp"

class Location;

class Server
{
    private:
        std::string _root;
        std::string _host;
        std::map<std::string, std::string> _redirections;
        std::vector<std::string> _server_names;
        std::vector<Location*> _locations;
        std::map<int, std::string> _error_pages;
        size_t _client_max_body_size;
        unsigned int _port;

        int _fd;
    public:
        Server();
        ~Server();

        // Setters
        void setRoot(const std::string& root);
        void setPort(unsigned int port);
        void setHost(const std::string& host);
        void setServerName(const std::string& name);
        void setErrorPage(int code, const std::string& path);
        void setClientMaxBodySize(size_t size);
        void setLocation(Location* location);
        void setRedirections(std::string& key, const std::string& value);
        void setIndex(const std::string& index);
        void setMethods(const std::string& method);
        void setAutoindex(bool autoindex);
        
        // Getters
        const std::string &getRoot() const;
        const std::string &getHost() const;
        const std::map<std::string, std::string> &getRedirections() const;
        const std::string &getIndex() const;
        const std::vector<std::string> &getServerNames() const;
        const std::vector<Location*> &getLocations() const;
        const std::vector<std::string> &getMethods() const;
        const std::map<int, std::string> &getErrorPages() const;
        bool getAutoindex() const;
        const unsigned int &getPort() const;
        size_t getClientMaxBodySize() const;

        // Sockets
        int getFd() const;
        void initSockets();
        static void setNonBlocking(int fd);
};

std::ostream& operator<<(std::ostream& os, const Server& server);


#endif

