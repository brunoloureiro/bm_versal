#pragma once

#include "const.hpp"

#define BAREMETAL

#define BUFFER_SIZE 1250
#define TIME_FORMAT "%f"
#define DOUBLE_FORMAT "%.9f"

//#define SW_DEBUGGING

// disable time.h for debugging purposes
//  -- unfortunately, it seems that time.h has some issues in baremetal
//#define DISABLE_TIMESTAMPS


extern "C"{
    int gettimeofday(struct timeval *tv, void *tz);

    int _gettimeofday(struct timeval *tv, void *tz);

    //int _gettimeofday(struct timeval *tv, struct timezone *tz);
}

#include "adf/new_frontend/types.h"

typedef int32_t BenchmarkInput;
typedef int32_t BenchmarkOutput;


#ifdef BAREMETAL
    #ifndef SW_DEBUGGING
        namespace common{
            void usleep(unsigned long useconds);
            void sleep(unsigned int seconds);
        }
            
    #else
        void usleep(int t);
    #endif
    
    extern "C" {
        #include <stdio.h>
        #include <stdlib.h>
    }
    double get_curr_time();
#else
    void usleep(int t);
#endif