#pragma once

#include "const.hpp"

#define BAREMETAL

#define BUFFER_SIZE 1250
#define TIME_FORMAT "%f"
#define DOUBLE_FORMAT "%.9f"

#define SW_DEBUGGING

// disable time.h for debugging purposes
//  -- unfortunately, it seems that time.h has some issues in baremetal
#define DISABLE_TIMESTAMPS

extern "C"{
    int gettimeofday(struct timeval *tv, void *tz);

    int _gettimeofday(struct timeval *tv, void *tz);

    //int _gettimeofday(struct timeval *tv, struct timezone *tz);
}

#ifdef BAREMETAL
    #ifndef SW_DEBUGGING

    #ifdef __cplusplus
    extern "C" {
    #endif
        #include <sleep.h>
    #ifdef __cplusplus
    }
    #endif

    #else
        void usleep(int t);
    #endif
    
#ifdef __cplusplus
extern "C" {
#endif
    #include <stdio.h>
    #include <stdlib.h>
    #include <time.h>
#ifdef __cplusplus
}
#endif
    double get_curr_time();
#else
    void usleep(int t);
#endif