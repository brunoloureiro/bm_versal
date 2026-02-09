#pragma once

#include "common.hpp"
#include "settings.hpp"
#include "timer.hpp"

#ifndef USE_C_STRING

#include <iostream>
#include <string>
#include <sstream>

#ifdef ENABLE_ETHERNET
    #include "ethernet_channel.hpp"
#else
    #include "terminal_channel.hpp"
#endif

// including libLogHelper's common.hpp

//
// Created by fernando on 07/03/2022.
//

//#ifndef LIB_LOGHELPER_COMMON_HPP
//#define LIB_LOGHELPER_COMMON_HPP

#define DEBUG_LH

inline std::string _exception_info(const std::string &message, const std::string &file, int line) {
    #ifdef DEBUG_LH
        return message + " - FILE:" + file + ":" + std::to_string(line) + "\n";
    #else
        return "";
    #endif
}

#define EXCEPTION_MESSAGE(message) std::cerr << _exception_info(message, __FILE__, __LINE__)
#define DEBUG_MESSAGE(message) std::cout << _exception_info(message, __FILE__, __LINE__)
#define THROW_EXCEPTION(message) std::throw_with_nested(std::runtime_error(_exception_info(message, __FILE__, __LINE__)))

typedef enum {
    LOCAL_ONLY = 0,
    UDP_ONLY = 1,
    LOCAL_AND_UDP = 2
} LoggingType;

    // #ifndef LOGGING_TYPE
    // #define LOGGING_TYPE LOCAL_ONLY
    // #endif

//#endif //LIB_LOGHELPER_COMMON_HPP

// TO-DO:

class Logger{
public:
    void start_log_file();
    void end_log_file();
    void start_iteration();
    void end_iteration();
    void error_count(size_t n_errors);

    void info(const std::string msg);
    void warning(const std::string msg);
    void error(const std::string msg);
    void debug(const std::string msg);
    void perf(const std::string msg);
    void log_info_detail(const std::string msg) { logging_channel.send("#INF " + msg); }
    void log_error_detail(const std::string msg)  { logging_channel.send("#ERR " + msg); }
    //void log_info_count(size_t info_count) { logging_channel.send("#INF " + msg); }    

protected:
    // settings
    size_t log_every = settings::log_every;
    size_t max_errors_per_iteration = settings::max_errors_in_iteration;
    bool terminate_on_consecutive_errors = settings::terminate_on_consecutive_errors;

    bool iterating = false;
    bool started = false;
    bool ended = false;
    
    size_t iteration_number;
    size_t total_kernel_errors = 0;
    size_t last_iter_with_errors = 0;
    double acc_kernel_time = 0;

    Timer kernel_timer = Timer();

    #ifdef ENABLE_ETHERNET
        EthernetChannel logging_channel = EthernetChannel(settings::server_address, settings::server_port);
    #else
        TerminalChannel logging_channel = TerminalChannel();
    #endif
};

#endif // not USE_C_STRING