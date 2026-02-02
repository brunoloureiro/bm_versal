#ifndef TIMER
#define TIMER

#include "common.hpp"
#include "const.hpp"

#ifdef USE_C_STRING
    #include "b_string.hpp"
#else
    #include <string>
#endif

#ifdef BAREMETAL

    #ifndef DISABLE_TIMESTAMPS
         TODO: FIND THE PROPER BAREMETAL LIB TO COUNT CLOCK CYCLES (cannot actually use time)
        #ifdef __cplusplus
        extern "C" {
        #endif
            #include <time.h>
        #ifdef __cplusplus
        }
        #endif
        typedef timespec TimerClock;
    #else
        typedef double TimerClock;
    #endif
#else
    #include <chrono>
    typedef std::chrono::time_point<std::chrono::high_resolution_clock> TimerClock;
#endif // END BAREMETAL/ELSE


class Timer {
public:
    void tic();
    void toc();
    double diff_time();
    #ifdef USE_C_STRING
        SString diff_time_str();
    #else
        std::string diff_time_str();
    #endif
private:
    TimerClock start, end;
    double diff = 0.0;
};

#endif // TIMER