#ifndef LOCATION_HPP
#define LOCATION_HPP

#include "../main.hpp"

class Location
{
    private:
        std::string _path;
        std::string _index;
        std::vector<std::string> _methods;
        std::string _redirection;
        bool _autoindex;
    public:
        Location();
        ~Location();

        void setPath(const std::string& path);
        void setIndex(const std::string& index);
        void setMethod(const std::string& method);
        void setRedirection(const std::string& redirection);
        void setAutoindex(bool autoindex);
        
        const std::string &getPath() const;
        const std::string &getIndex() const;
        const std::vector<std::string> &getMethods() const;
        const std::string &getRedirection() const;
        bool getAutoindex() const;
};

#endif