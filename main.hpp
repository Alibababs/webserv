#ifndef MAIN_HPP
#define MAIN_HPP

#include <iostream>
#include <fstream>
#include <cstdlib>
#include <sstream>
#include <exception>
#include <vector>
#include <map>
#include <algorithm>

#include "Config/Server.hpp"

class Server;

void parsing(const std::string &path, std::vector<Server*> &servers);

#endif