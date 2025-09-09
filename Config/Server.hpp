#ifndef SERVER_HPP
#define SERVER_HPP

#include "../main.hpp"
#include "Location.hpp"

class Location;

class Server
{
    private:
        std::string _root;
        std::string _host;
        std::string _redirection;
        std::vector<unsigned int> _listen; // Ports
        std::vector<std::string> _server_names;
        std::vector<Location*> _locations;
        std::map<int, std::string> _error_pages;
        size_t _client_max_body_size;
    public:
        Server();
        ~Server();

        void setRoot(const std::string& root);
        void setHost(const std::string& host);
        void setListen(unsigned int port);
        void setServerName(const std::string& name);
        void setErrorPage(int code, const std::string& path);
        void setClientMaxBodySize(size_t size);
        void setLocation(Location* location);
        void setRedirection(const std::string& redirection);
        void setIndex(const std::string& index);
        void setMethod(const std::string& method);
        void setAutoindex(bool autoindex);
        
        const std::string &getRoot() const;
        const std::string &getHost() const;
        const std::string &getRedirection() const;
        const std::string &getIndex() const;
        const std::vector<unsigned int> &getListen() const;
        const std::vector<std::string> &getServerNames() const;
        const std::vector<Location*> &getLocations() const;
        const std::vector<std::string> &getMethods() const;
        const std::map<int, std::string> &getErrorPages() const;
        bool getAutoindex() const;
        size_t getClientMaxBodySize() const;
};

std::ostream& operator<<(std::ostream& os, const Server& server);


#endif

