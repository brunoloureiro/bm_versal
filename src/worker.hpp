#pragma once

#include "settings.hpp"
#include "timer.hpp"
#include "logger.hpp"
#include "xilsem_helper.hpp"

#ifdef ENABLE_ETHERNET
    #include "ethernet_channel.hpp"
#else
    #include "terminal_channel.hpp"
#endif

class Worker{
public:
    void open_beam();
    void close_beam();
    void start_iteration();
    void end_iteration();
    void log_performance_metrics();
    XilSEMHelper xilsem_helper;
    
    Worker(Logger &external_logger, XilSEMHelper xsem_helper): logger(external_logger), xilsem_helper(xsem_helper) {log_timer.tic();}

private:
    // probably not the best way to implement this
    // maybe having a normal parameter would be best
    double log_performance_every = settings::log_performance_every;

    bool iterating = false;
    bool started = false;
    bool beam_open = false;

    double time_since_logging = 0.0;
    bool first_iteration = true;

    Timer log_timer = Timer();
    Logger logger;
    #ifdef ENABLE_ETHERNET
        EthernetChannel comm_channel = EthernetChannel(settings::server_address, settings::server_port);
    #else
        TerminalChannel comm_channel = TerminalChannel();
    #endif
};