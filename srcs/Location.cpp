#include "Location.hpp"

Location::Location()
{
    _autoindex = false;
}
 
Location::~Location()
{
}

// Setters
void Location::setPath(const std::string& path) { _path = path; }
void Location::setIndex(const std::string& index) { _index.push_back(index); }
void Location::setMethods(const std::string& method) { _methods.push_back(method); }
void Location::setAutoindex(bool autoindex) { _autoindex = autoindex; }
void Location::setRedirections(std::string& key, const std::string& value) { _redirections[key] = value; }

// Getters
const std::string &Location::getPath() const { return _path; }
const std::vector<std::string> &Location::getIndex() const { return _index; }
const std::vector<std::string> &Location::getMethods() const { return _methods; }
bool Location::getAutoindex() const { return _autoindex; }
const std::map<std::string, std::string> &Location::getRedirections() const { return _redirections; }
