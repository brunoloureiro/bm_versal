#include "timer.hpp"

#ifdef USE_C_STRING
    #include "b_string.hpp"
#else
    #include <iostream>
    #include <fstream>
    #include <sstream>
    #include <string>
#endif

#ifdef BAREMETAL

    extern "C" {
        #include <stdio.h>
        #include <stdlib.h>
    }

#else
    #include <chrono>
#endif


#ifdef BAREMETAL
    void Timer::tic() {
    #ifndef DISABLE_TIMESTAMPS
        /*
        int err = clock_gettime(0, &start);
        if (err != RETURN_SUCCESS){
            printf("Error when getting time for tic(): %d", err);
            exit(err);
        }
        */
       start = get_curr_time();
    #else
        start = get_curr_time();
    #endif
    }

    

#else //not baremetal
    void Timer::tic() {
        start = std::chrono::high_resolution_clock::now();
    }
#endif

#ifdef BAREMETAL
    void Timer::toc() {
        #ifndef DISABLE_TIMESTAMPS
        /*
        int err = clock_gettime(0, &end);
        if (err != RETURN_SUCCESS){
            printf("Error when getting time for toc(): %d", err);
            exit(err);
        }
            diff = static_cast<float>(end.tv_sec - start.tv_sec) + (static_cast<float>(end.tv_nsec - start.tv_nsec) / NSEC_IN_SEC);
        */
       end = get_curr_time();
       diff = end - start;
        #else
            end = get_curr_time();
            diff = end - start;
        #endif
    }
#else
    void Timer::toc() {
        end = std::chrono::high_resolution_clock::now();
        diff = std::chrono::duration<double>(end - start).count();
    }
#endif

double Timer::diff_time() {
    return diff;
}

#ifdef USE_C_STRING
    SString Timer::diff_time_str() {
        SString str;
        sprintf(
            str.string,
            TIME_FORMAT "s",
            diff
        );
        return str;
    }
#else
    std::string Timer::diff_time_str() {
            std::ostringstream oss;
            oss << diff << "s";
            return oss.str();
    }
#endif