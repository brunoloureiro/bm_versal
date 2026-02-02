#include "common.hpp"

#ifdef DISABLE_TIMESTAMPS
double FUNC_CALL_CNTR = 0;
#endif

#ifdef BAREMETAL
    
    extern "C"{
        int gettimeofday(struct timeval *tv, void *tz){
            return 0;
        }

        int _gettimeofday(struct timeval *tv, void *tz){
        //int _gettimeofday(struct timeval *tv, struct timezone *tz){
            return 0;
        }
    }

    #ifndef DISABLE_TIMESTAMPS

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

    #else

    double get_curr_time(){
        double t = FUNC_CALL_CNTR;
        FUNC_CALL_CNTR++;
        return t;
    }

    #endif 
#endif //end BAREMETAL

// XilSEM's lib already defines usleep(), but we don't have that when debugging "BAREMETAL" in software,
// so we should define it in these situations (not BAREMETAL, or when debugging in SW)
#if !defined(BAREMETAL) || defined(SW_DEBUGGING)
    #include <chrono>
    #include <thread>
    void usleep(int t){
        std::this_thread::sleep_for(std::chrono::milliseconds(t));
    }
#endif