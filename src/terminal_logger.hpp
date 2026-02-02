#ifndef TERMINAL_LOGGER
#define TERMINAL_LOGGER

#include "common.hpp"

#ifdef USE_C_STRING
    #include "b_string.hpp"
#else
    #include <iostream>
    #include <string>
#endif

class TerminalLogger{
public:
    #ifdef USE_C_STRING
        void info(const SString &msg) { printf("[INFO] %s\n", msg.string); }
        void warning(const SString &msg) { printf("[WARNING] %s\n", msg.string); }
        void error(const SString &msg) { printf("[ERROR] %s\n", msg.string); }
        void debug(const SString &msg) { printf("[DEBUG] %s\n", msg.string); }
        void perf(const SString &msg) { printf("[PERF] %s\n", msg.string); }

        void info(const char* &msg) { printf("[INFO] %s\n", msg); }
        void warning(const char* &msg) { printf("[WARNING] %s\n", msg); }
        void error(const char* &msg) { printf("[ERROR] %s\n", msg); }
        void debug(const char* &msg) { printf("[DEBUG] %s\n", msg); }
        void perf(const char* &msg) { printf("[PERF] %s\n", msg); }
    #else
        void info(const std::string &msg) { std::cout << "[INFO] " << msg << "\n"; }
        void warning(const std::string &msg) { std::cout << "[WARNING] " << msg << "\n"; }
        void error(const std::string &msg) { std::cerr << "[ERROR] " << msg << "\n"; }
        void debug(const std::string &msg) { std::cout << "[DEBUG] " << msg << "\n"; }
        void perf(const std::string &msg) { std::cout << "[PERF] " << msg << "\n"; }
    #endif
};

#endif //TERMINAL_LOGGER