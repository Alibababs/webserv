#ifndef MAIN_HPP
#define MAIN_HPP

#include <iostream>
#include <fstream>
#include <cstdlib>
#include <sstream>
#include <exception>
#include <vector>
#include <map>

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>

#include "Server.hpp"

#define BUFFER_SIZE 30000

class Server;

void parsing(const std::string &path, std::vector<Server*> &servers);

#endif