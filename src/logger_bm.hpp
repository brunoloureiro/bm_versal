#pragma once

#include "settings.hpp"
#include "timer.hpp"
#include "common.hpp"

#ifdef USE_C_STRING

#include <cstring>
#include "b_string.hpp"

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

#define DEBUG
inline SString _exception_info(const char *message, const char *file, int line){
    SString str_buffer;
    #ifdef DEBUG
        sprintf(
            str_buffer.string,
            "%s - FILE:%s:%d\n",
            message,
            file,
            line
        );
    #else
        sprintf(
            str_buffer.string,
            "",
        );
    #endif
    return str_buffer;
}

inline void print_from_sstring(
    FILE *stream,
    SString const &msg
){
    fprintf(
        stream,
        "%s",
        msg.string
    );
}

#define EXCEPTION_MESSAGE(message) print_from_sstring(stderr, _exception_info(message, __FILE__, __LINE__))
#define DEBUG_MESSAGE(message) print_from_sstring(stdout, _exception_info(message, __FILE__, __LINE__))
#define THROW_EXCEPTION(message) print_from_sstring(stderr, _exception_info(message, __FILE__, __LINE__)) //TODO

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

    void info(SString &msg);
    void warning(SString &msg);
    void error(SString &msg);
    void debug(SString &msg);
    void perf(SString &msg);
    void log_info_detail(SString &msg);
    void log_error_detail(SString &msg);

    void info(char* msg);
    void warning(char* msg);
    void error(char* msg);
    void debug(char* msg);
    void perf(char* msg);
    

protected:
    // settings
    size_t const log_every = settings::log_every;
    size_t const max_errors_per_iteration = settings::max_errors_in_iteration;
    bool const terminate_on_consecutive_errors = settings::terminate_on_consecutive_errors;

    bool iterating = false;
    bool started = false;
    bool ended = false;


    size_t iteration_number;
    size_t total_kernel_errors = 0;
    size_t last_iter_with_errors;
    double acc_kernel_time = 0;

    Timer kernel_timer = Timer();

    #ifdef ENABLE_ETHERNET
        EthernetChannel logging_channel = EthernetChannel(settings::server_address, settings::server_port);
    #else
        TerminalChannel logging_channel = TerminalChannel();
    #endif
};

#endif // USE_C_STRING