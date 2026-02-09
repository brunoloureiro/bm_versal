#include "common.hpp"
#include "sleep.h"

#ifdef DISABLE_TIMESTAMPS
double FUNC_CALL_CNTR = 0;
#endif

#ifdef BAREMETAL
    #include <cstdint>
    static inline uint64_t read_sys_counter() {
        uint64_t val;
        asm volatile ("mrs %0, CNTPCT_EL0" : "=r"(val));
        return val;
    }

    static inline uint32_t read_counter_freq() {
        uint32_t freq;
        asm volatile ("mrs %0, CNTFRQ_EL0" : "=r"(freq));
        return freq;
    }

    // This is NOT wall-clock; it is simply a local timestamp
    double get_curr_time(){
        uint32_t freq = read_counter_freq();
        uint64_t t_now = read_sys_counter();
        double seconds_since_start = double(t_now) / double(freq);
        
        return seconds_since_start;
    }

    /*
    Quick reference for structs:

    struct timeval {
        time_t      tv_sec;     // seconds
        suseconds_t tv_usec;    // microseconds
    };

    struct timezone {
        int tz_minuteswest;     // minutes west of Greenwich 
        int tz_dsttime;         // type of DST correction 
    };

    */

    #define MILLI_TO_MICROSECONDS 1000

    
    #include <time.h>
    extern "C"{        
        int gettimeofday(struct timeval *tv, void *tz){
            return _gettimeofday(tv, tz);
        }

        int _gettimeofday(struct timeval *tv, void *tz){
        //int _gettimeofday(struct timeval *tv, struct timezone *tz){
            if (tv == NULL){
                return -1;
            }

            double curr_time = get_curr_time();
            time_t seconds = (time_t)curr_time;
            suseconds_t milliseconds = (suseconds_t) (curr_time - double(seconds));

            tv->tv_sec = seconds;
            tv->tv_usec = milliseconds * MILLI_TO_MICROSECONDS;

            return 0;
        }
    }
    

    #ifndef DISABLE_TIMESTAMPS

    /*
    double get_curr_time(){
        timespec curr_time;

        int err = clock_gettime(0, &curr_time);
        if (err != RETURN_SUCCESS){
            printf("Error when getting time for tic(): %d", err);
            exit(err);
        }

            double t = static_cast<float>(curr_time.tv_sec) + (static_cast<float>(curr_time.tv_nsec) / NSEC_IN_SEC);
            double t = (double) curr_time;
        return t;
    }
    */

    #else

    double get_curr_time(){
        double t = FUNC_CALL_CNTR;
        FUNC_CALL_CNTR++;
        return t;
    }

    #endif 
#endif //end BAREMETAL

namespace common{
    void usleep(unsigned long useconds){
        ::usleep(useconds);
    }
    
    void sleep(unsigned int seconds){
        ::sleep(seconds);
    }
}

// XilSEM's lib already defines usleep(), but we don't have that when debugging "BAREMETAL" in software,
// so we should define it in these situations (not BAREMETAL, or when debugging in SW)
#if !defined(BAREMETAL) || defined(SW_DEBUGGING)
    #include <chrono>
    #include <thread>
    void usleep(int t){
        std::this_thread::sleep_for(std::chrono::milliseconds(t));
    }
#endif