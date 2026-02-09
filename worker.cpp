#include "worker.hpp"
#include "commands.hpp"
#include "timer.hpp"
#include "cips_helper.hpp"

void Worker::log_performance_metrics(){
    #ifdef USE_C_STRING
        logger.info(cips::get_performance_metrics().string);
    #else
        logger.info(cips::get_performance_metrics());
    #endif
}

void Worker::open_beam(){
    if (!beam_open){
        logger.debug("opening beam");
    }
    comm_channel.send(OPEN_BEAM_CMD);
    beam_open = true;
}

void Worker::close_beam(){
    logger.debug("closing beam");
    comm_channel.send(CLOSE_BEAM_CMD);
    beam_open = false;
}

void Worker::start_iteration(){
    started = true;
    // TO-DO
    // assert not iterating
    iterating = true;
}

void Worker::end_iteration(){
    // TO-DO:
    // assert started
    // assert iterating

    // not a very good way to go about it, but it works for now
    // TO-DO:
    // proper time checks (rather than relying on Timer which is not meant for this)
    // and maybe a second thread (in bare-metal... sounds fun)
    
    log_timer.toc();
    time_since_logging += log_timer.diff_time();
    bool log_this_iteration = (first_iteration) | (time_since_logging >= log_performance_every);
    if (log_this_iteration){
        log_performance_metrics();
        time_since_logging = 0;
    }
    log_timer.tic();
    first_iteration = false;
    iterating = false;
}