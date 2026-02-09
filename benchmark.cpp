#include "benchmark.hpp"


#ifndef USE_C_STRING

    extern "C" {
        #include <string.h>
    }

#endif

#ifdef BAREMETAL

    extern "C" {
        #include <stdio.h>
        #include <stdlib.h>
    }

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
    BenchmarkInput* Benchmark::load_input_data() {
        logger.debug("Initializing input data");
        
        for (int input_index = 0; input_index < settings::input_count; ++input_index){
            // for now, just create "different" inputs with the same values
            int data = 0x00010000;
            for (int element_index = 0; element_index < settings::input_size; ++element_index){
                int this_index = (input_index * settings::input_size) + element_index;
                input_data[this_index] = data;
		        data += 0x00020002;
                std::ostringstream debug_message;
                debug_message << "input #" << input_index
                    << " idx=" << element_index
                    << "(pos=" << this_index << ") -- 0x" << std::hex << input_data[this_index];
                logger.debug(debug_message.str());
                common::usleep(50);
            }
        }
        
        return input_data;
    }

    /// Stub for loading golden outputs
    BenchmarkOutput* Benchmark::load_golden() {
        logger.debug("Initializing golden data");

        for (int golden_index = 0; golden_index < settings::input_count; ++golden_index){
            // for now, compute golden in the CPU.
            // realistically, this should be either loaded from storage, or hard-coded (probably bad)
            BenchmarkInput input_element;
            BenchmarkOutput golden_element, temp_real, temp_imag;
            for (int element_index = 0; element_index < settings::golden_size; ++element_index){
                int this_index = (golden_index * settings::golden_size) + element_index;

                input_element = (int32_t)input_data[this_index];
			    temp_real = (input_element & 0xFFFF) + ((input_element & 0xFFFF0000)>>16);
			    temp_imag = (input_element & 0xFFFF) - ((input_element & 0xFFFF0000)>>16);
			    golden_element =  ((temp_real - temp_imag) << 16) + temp_real + temp_imag;

                golden_data[this_index] = golden_element;
                std::ostringstream debug_message;
                debug_message << "golden #" << golden_index
                    << " idx=" << element_index
                    << "(pos=" << this_index << ") -- 0x" << std::hex << golden_element
                    << "  (input = 0x" << std::hex << input_element << ")";
                logger.debug(debug_message.str());
                common::usleep(50);
            }
        }
        
        return golden_data;
    }

    /// Error check function
    bool Benchmark::has_error(
        int num_elem,
        const BenchmarkOutput* output,
        const BenchmarkOutput* golden,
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

    InferenceResult Benchmark::run_inference(BenchmarkInput* input_data){
        // clear everything just to make sure
        for (int i = 0; i < output_length; ++i){
            output_data[i] = 0xABCDEF00;
        }

        aie_graph_control::run_kernel(input_data, output_data, logger);

        InferenceResult result = InferenceResult{
            .output = output_data,
            .inference_error = false
        };
        common::usleep(50);
        return result;
    }
}