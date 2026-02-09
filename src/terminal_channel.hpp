#pragma once

#include "common.hpp"


//TODO: Remove
#ifdef USE_C_STRING
    #include "b_string.hpp"
#else
    #include <iostream>
    #include <string>
#endif

#include <queue>

class TerminalChannel{
public:
    #ifdef USE_C_STRING
        void send(const SString &msg, bool newline=true);
        void send(const char* msg, bool newline=true);
    #else
        void send(const std::string &msg, bool newline=true);
    #endif
private:
    bool printing = false;

    void send_message(const std::string &msg);

    std::queue<std::string> message_queue;
};

