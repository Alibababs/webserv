#ifndef LOCATION_HPP
#define LOCATION_HPP

#include "main.hpp"

class Location
{
    private:
        std::string _path;
        std::vector<std::string> _index;
        std::vector<std::string> _methods;
        std::map<std::string, std::string> _redirections;
        bool _autoindex;
    public:
        Location();
        ~Location();

        void setPath(const std::string& path);
        void setIndex(const std::string& index);
        void setMethods(const std::string& method);
        void setRedirections(std::string& key, const std::string& value);
        void setAutoindex(bool autoindex);
        
        const std::string &getPath() const;
        const std::vector<std::string>  &getIndex() const;
        const std::vector<std::string> &getMethods() const;
        const std::map<std::string, std::string> &getRedirections() const;
        bool getAutoindex() const;
};

#endif