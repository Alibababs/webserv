#ifndef MAIN_HPP
#define MAIN_HPP

#include <iostream>
#include <fstream>
#include <cstdlib>
#include <sstream>
#include <exception>
#include <vector>
#include <map>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <csignal>
#include <cerrno>
#include <sstream>
#include <dirent.h>
#include <stdlib.h>
#include <ctime>

#include "Server.hpp"
class Server;

#define MAX_EVENTS 1024
#define BUFFER_SIZE 4096
#define TIMEOUT 5

extern volatile sig_atomic_t sigintSignal;

void parsing(const std::string &path, std::vector<Server *> &servers);
void strTolower(std::string &str);

#endif
