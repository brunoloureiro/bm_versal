// This file will have settings for the bare-metal implementation
// Since we are not calling an executable, we cannot pass command line arguments

#pragma once

#include "common.hpp"

#ifdef USE_C_STRING
    #include "b_string.hpp"
#else
    #include <string>
#endif

//#define ENABLE_ETHERNET

#ifdef ENABLE_ETHERNET

extern "C" {
    #include <sys/types.h> 
    #include <sys/socket.h> 
    #include <arpa/inet.h> 
    #include <netinet/in.h> 
}

#endif

// Un/define to disable/enable terminal logging
//   this is mostly useful when sending logs over the ethernet
//   and printing some messages to the terminal is desired for debugging
#define TERMINAL_LOGGING

// Un/define to simulate SDCs at a high-level (modifying output)
#define SIMULATE_SDCS

// Enable XilSEM error injections (for debugging/testing purposes)
#define ENABLE_XILSEM_INJECTIONS 

namespace settings {
    bool const terminal_logging = true;

    int const max_iterations = 999999;

    bool const include_warmup = true;
    int const warmup_iterations = 5;

    // Model const graph = benchmarkGraph;

    // TODO: Update for new BM

    // how many different inputs we have total
    //int const input_count = 32;
    int const input_count = 2;
    // each input generates an output (1 <=> 1)
    int const output_count = input_count;

    // size of each input
    int const input_size = 128;
    // size of each output (may differ from input size)
    int const golden_size = 128;

    
    const int aie_cycles_per_iteration = 4;
    const int aie_graph_input_multiplier = 4;
    const int aie_graph_output_multiplier = 4;

    const int aie_max_wait_cycles_multiplier = 10;

    // error-checking settings

    double const comparison_threshold = 1e-5;

    // logging settings

    size_t const log_xilsem_every = 1;

    size_t const log_every = 1;

    double const log_performance_every = 1.0;

    size_t const max_errors_in_iteration = 500;
    bool const terminate_on_consecutive_errors = true;
    size_t const minimum_iteration_gap_between_sdcs = 5;
    
    // server settings

    #ifdef ENABLE_ETHERNET
        in_addr_t const server_address = inet_addr("192.168.1.6");
        in_port_t const server_port = 1026;
    #endif

    // values for logging purposes

    // not ideal to have these hard-coded, but...

    #define HOST_NAME "TE0950"
    #define BENCHMARK_NAME "GeMM"

    #ifdef USE_C_STRING
        const char host_name[] = HOST_NAME;
        const char benchmark_name[] = BENCHMARK_NAME;
    #else
        std::string const host_name = HOST_NAME;
        std::string const benchmark_name = BENCHMARK_NAME;
    #endif

    // TO-DO: concat strings instead of hard-coding it

    #ifdef TERMINAL_LOGGING
        #define CONSOLE_LOGGING_STRING "enableconsolelog=True" 
    #else
        #define CONSOLE_LOGGING_STRING "enableconsolelog=False"
    #endif

    // TODO: fix this
    #define TEST_INFO_PREAMBLE "framework:BareMetal framework_version:0.1.5 device:VE2302 testsamples=32 "
    #define TEST_INFO_POST " model=GeMM log_interval=10 skip_warmup=False warmup=5 simulate_seu=False debug=False"

    #ifdef USE_C_STRING
        #define TEST_INFO TEST_INFO_PREAMBLE CONSOLE_LOGGING_STRING TEST_INFO_POST
    #else
        std::string const test_info_pre = TEST_INFO_PREAMBLE;
        std::string const console_logging_str = CONSOLE_LOGGING_STRING;
        std::string const test_info_post = TEST_INFO_POST;
        std::string const test_info = test_info_pre + console_logging_str + test_info_post;
    #endif

    // TO-DO: check that XilSEM is working properly instead of hard-setting the flag
    bool const ecc_status = true;

    int const max_iterations_after_xilsem_error = 5;

} // END NAMESPACE SETTINGS