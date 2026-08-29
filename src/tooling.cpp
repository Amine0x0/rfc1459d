#include <iostream>
#include "../includes/Tooling.hpp"

const char* const Color::reset  = "\033[0m";
const char* const Color::red    = "\033[31m";
const char* const Color::green  = "\033[32m";
const char* const Color::yellow = "\033[33m";
const char* const Color::purple = "\033[35m";


void tooling::PrettyLog(const LogType type, const std::string& msg){
    switch(type){
        case LOG_ERROR:
            std::cout << Color::red << msg << Color::reset << std::endl;
            break;
        case LOG_INFO:
            std::cout << Color::yellow << msg << Color::reset << std::endl;
            break;
        case LOG_SUCCESS:
            std::cout << Color::green << msg << Color::reset << std::endl;
            break;
        case LOG_DEV:
            std::cout << Color::purple << msg << Color::reset << std::endl;
            break;
        default:
            std::cout << msg << std::endl;
            break;
    }
    return ;
}