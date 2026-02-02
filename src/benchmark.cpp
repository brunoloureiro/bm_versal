#include "benchmark.hpp"
#include "logger.hpp"
#include "worker.hpp"

#ifndef USE_C_STRING

#ifdef __cplusplus
extern "C" {
#endif
    #include <string.h>
#ifdef __cplusplus
}
#endif

#endif

#ifdef BAREMETAL

#ifdef __cplusplus
extern "C" {
#endif
    #include <stdio.h>
    #include <stdlib.h>
#ifdef __cplusplus
}
#endif


#else

    // No-go in BareMetal
    // so we are not using it anymore at all
    /*
    #include <vector>
    #include <cstdlib>
    #include <algorithm>
    */
#endif

namespace aie_benchmark{
    /// Stub for loading input data
    int load_input_data(int32_t** input_data) {
        const int size = settings::input_count * settings::input_size;
        *input_data = (int32_t*)malloc(sizeof(int32_t) * size);

        if(!input_data) {
            printf("Allocation of memory failed \n");
            return GENERIC_ERROR;
        }

        const int the_data[size] = {
            1, 2, 3,
            4, 5, 6
        };

        memcpy(*input_data, the_data, sizeof(int32_t) * size);

        return RETURN_SUCCESS;
        
    }

    /// Stub for loading golden outputs
    int load_golden(int32_t** golden_data) {
        const int size = settings::input_count * settings::golden_size;

        *golden_data = (int32_t*)malloc(sizeof(int32_t) * size);

        if(!golden_data) {
            printf("Allocation of memory failed \n");
            return GENERIC_ERROR;
        }

        const int the_golden[size] = {
            2, 4, 6,
            8, 10, 12
        };

        memcpy(*golden_data, the_golden, sizeof(int32_t) * size);

        return RETURN_SUCCESS;
        
    }

    Benchmark load_model(){
        return Benchmark();
    }

    /// Error check function
    bool has_error(
        int num_elem,
        const int* output,
        const int* golden,
        Logger &logger,
        Worker &worker,
        int input_index,
        int iteration
    ) {
        bool err = false;
        // removing size comparison for now
        // not sure if it makes sense considering how the AIE works
        
        bool err_this_element = false;
        size_t err_count = 0;
        for (int i = 0; i < num_elem; ++i) {
            // for now let's keep the err_string per-element
            #ifdef USE_C_STRING
                SString err_string;
            #else
                std::ostringstream err_string_stream;
            #endif
            err_this_element = false;

            if (std::abs(output[i] - golden[i]) > settings::comparison_threshold){
                // if first time seeing an error, close the beam
                if (!err){
                    worker.close_beam();
                    #ifdef USE_C_STRING
                        SString first_err_string;
                        sprintf(
                            first_err_string.string,
                            "SDC image_index:%d iteration:%d",
                            input_index,
                            iteration
                        );
                    #else
                        std::ostringstream first_err_string_stream;
                        first_err_string_stream << "SDC"
                        << " image_index:" << input_index
                        << " iteration:" << iteration;
                        std::string first_err_string = first_err_string_stream.str();
                    #endif
                    logger.error(first_err_string);
                    
                }
                err = true;

                err_this_element = true;
                err_count++;

                // sample log: index:184887 e:168 r:169

                #ifdef USE_C_STRING
                    sprintf(
                        err_string.string,
                        "index:%d e:%d r:%d",
                        i,
                        golden[i],
                        output[i]
                    );
                #else
                    std::string index_str = err_count == 1 ? " index:" : "index:";
                    err_string_stream << index_str << i
                    << " e:" << golden[i]
                    << " r:" << output[i];
                #endif   
            }

            // logging logic goes here.
            // do we log each element in a different line? let's start with this
            if (err_this_element){
                #ifndef USE_C_STRING
                    std::string err_string = err_string_stream.str();
                #endif
                logger.error(err_string);
            }            
        }

        if (err | (err_count > 0)){
            logger.error_count(err_count);
            return true;
        }else{
            return false;
        }
        
    }

    /// Stub for running inference
    InferenceResult Benchmark::run_inference(int* input_data){
        // Dummy behavior: just return the input scaled
        const int size = settings::input_size;
        int* output_data = (int32_t*)malloc(sizeof(int32_t) * size);

        if(!output_data) {
            printf("Allocation of memory failed \n");
            InferenceResult result = InferenceResult(
                nullptr,
                true
            );
            return result;
        }

        for (int i = 0; i < size; i++){
            output_data[i] = input_data[i] * 2;
        }
        InferenceResult result = InferenceResult(
            output_data,
            false
        );
        //usleep(50);
        return result;
    }
}

