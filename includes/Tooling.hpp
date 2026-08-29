#ifndef TOOLING_HPP
#define TOOLING_HPP

#include <iostream>
#include <string>

struct Color {
    static const char* const reset;
    static const char* const red;
    static const char* const green;
    static const char* const yellow;
    static const char* const purple;
};

enum LogType {
    LOG_ERROR,  
    LOG_INFO,   
    LOG_SUCCESS,
    LOG_DEV,
};

namespace tooling {
    void PrettyLog(const LogType type, const std::string& msg);
}

std::string getCurrentTimestamp();
void PrintAsciiBanner();

#endif