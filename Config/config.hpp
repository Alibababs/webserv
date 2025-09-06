#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <iostream>
#include <fstream>
#include <cstdlib>
#include <sstream>
#include <exception>

class config
{
    private:

    public:
        config();
        ~config();

        void parsing(const std::string &path);
};

#endif