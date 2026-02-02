#include "timer.hpp"
#include "terminal_logger.hpp"
#include "logger.hpp"
#include "settings.hpp"
#include "xilsem_helper.hpp"
#include "xilsem_ipi.hpp"
#include "benchmark.hpp"
#include "worker.hpp"
#include "const.hpp"

#ifdef USE_C_STRING

#include "b_string.hpp"
#ifdef __cplusplus
extern "C" {
#endif
    #include <stdio.h>
    #include <stdlib.h>
#ifdef __cplusplus
}
#endif

#else
    #include <iostream>
    #include <sstream>
    #include <vector>
    #include <string>
#endif

using namespace settings;

// namespaces are probably supposed to have camel-case and stuff, 
// but that is too annoying to use
// update: re-worked into a class (which is also an attribute of Worker)
// namespace xilsem_helper = XilSEMHelper;

#define SIMULATE_SDCS

#ifdef SIMULATE_SDCS
    #include <random>

    #define SDC_CHANCE 5e-3
#endif

int main() {
    Logger logger = Logger();
    // could not figure out how to cascade-initialize everything through worker,
    //  had to do it the dumb way.
    XilSEMIPI xil_ipi = XilSEMIPI(logger);
    XilSEMHelper xil_helper = XilSEMHelper(logger, xil_ipi);
    Worker worker = Worker(logger, xil_helper);

    logger.start_log_file();

    xil_ipi.init_ipi();

    // ensure that the beam is closed while setting up
    worker.close_beam();

    #ifdef TERMINAL_LOGGING
        TerminalLogger terminal_logger = TerminalLogger();
    #endif

    Timer timer;
    timer.tic();
    aie_benchmark::Benchmark benchmark = aie_benchmark::load_model();
    timer.toc();

    {  // start PERF logging model loading

    #ifdef USE_C_STRING
        SString perf_load_model_string;
        sprintf(
            perf_load_model_string.string,
            "loaded_object:model load_time:%s",
            timer.diff_time_str().string
        );
    #else
        std::string perf_load_model_string = "loaded_object:model load_time:" + timer.diff_time_str();
    #endif

    logger.perf(perf_load_model_string);

    #ifdef TERMINAL_LOGGING
        #ifdef USE_C_STRING
            SString term_perf_load_model_string;
            sprintf(
                term_perf_load_model_string.string,
                "Model loaded in %s",
                timer.diff_time_str().string
            );
        #else
            std::string term_perf_load_model_string = "Model loaded in " + timer.diff_time_str();
        #endif
        terminal_logger.perf(term_perf_load_model_string);
    #endif

    }  // end PERF logging model loading

    int* inputs_ptr;
    int* golden_ptr;

    timer.tic(); // tic data loading
    int res = aie_benchmark::load_input_data(&inputs_ptr);
    if (res != RETURN_SUCCESS){
        #ifdef USE_C_STRING
            SString err_string;
            sprintf(
                err_string.string,
                "Error loading input data: %d\n",
                res
            );
            fprintf(stderr, "%s\n", err_string.string);
            fprintf(stdout, "%s\n", err_string.string);
        #else
            auto err_string = "Error loading input data: ";
            std::cerr << err_string << res << std::endl;
            std::cout << err_string << res << std::endl;
        #endif
        return(-1);
    }

    res = aie_benchmark::load_golden(&golden_ptr);
    if (res != RETURN_SUCCESS){
        #ifdef USE_C_STRING
            SString err_string;
            sprintf(
                err_string.string,
                "Error loading golden data: %d\n",
                res
            );
            fprintf(stderr, "%s\n", err_string.string);
            fprintf(stdout, "%s\n", err_string.string);
        #else
            auto err_string = "Error loading golden data: ";
            std::cerr << err_string << res << std::endl;
            std::cout << err_string << res << std::endl;
        #endif
        return(-1);
    }
    timer.toc(); // toc data loading

    {  // start PERF logging data loading

    #ifdef USE_C_STRING
        SString perf_load_data_string;
        sprintf(
            perf_load_data_string.string,
            "loaded_object:data load_time:%s",
            timer.diff_time_str().string
        );
    #else
        std::string perf_load_data_string = "loaded_object:data load_time:" + timer.diff_time_str();
    #endif

    logger.perf(perf_load_data_string);

    #ifdef TERMINAL_LOGGING
        #ifdef USE_C_STRING
            SString term_perf_load_data_string;
            sprintf(
                term_perf_load_data_string.string,
                "Data loaded in %s",
                timer.diff_time_str().string
            );
        #else
            std::string term_perf_load_data_string = "Data loaded in " + timer.diff_time_str();
        #endif
        terminal_logger.perf(term_perf_load_data_string);
    #endif

    } // end PERF logging data loading

    int total_iterations = 0;
    int total_errors = 0;

    int current_warmup_iterations = 0;
    int const expected_warmup_iterations = std::max(warmup_iterations, input_count);

    bool reset_script = false;

    for (int it = 0; it < max_iterations; ++it) {
        double iter_kernel_time = 0.0;
        double iter_compare_time = 0.0;
        int iter_error_count = 0;

        for (int input_index = 0; input_index < input_count; ++input_index) {
            // XilSEM check

            bool xilsem_error;
            bool xilsem_critical_error;
            bool iteration_err;

            bool log_xilsem_iteration = (total_iterations % log_xilsem_every == 0);

            timer.tic();
            xilsem_error = worker.xilsem_helper.check_stats_pre_iteration(log_xilsem_iteration);
            timer.toc();

            // The information is logged every time there is a change,
            // but we only log performance statistics every few iterations,
            // and when there are errors

            log_xilsem_iteration = log_xilsem_iteration | xilsem_error;

            if (log_xilsem_iteration){
                { // start PERF logging xilsem pre-check

                #ifdef USE_C_STRING
                    SString perf_xilsem_pre_check_str;
                    sprintf(
                        perf_xilsem_pre_check_str.string,
                        "xilsem_pre_iter_check:%s",
                        timer.diff_time_str().string
                    );
                #else
                    std::string perf_xilsem_pre_check_str = "xilsem_pre_iter_check:" + timer.diff_time_str();
                #endif

                logger.perf(perf_xilsem_pre_check_str);

                #ifdef TERMINAL_LOGGING
                    #ifdef USE_C_STRING
                        SString term_perf_xilsem_pre_check_str;
                        sprintf(
                            term_perf_xilsem_pre_check_str.string,
                            "XilSEM pre-iteration check took %s",
                            timer.diff_time_str().string
                        );
                    #else
                        std::string term_perf_xilsem_pre_check_str = "XilSEM pre-iteration check took " + timer.diff_time_str();
                    #endif
                    terminal_logger.perf(term_perf_xilsem_pre_check_str);
                #endif

                } // end PERF logging xilsem pre-check
            }

            // do not run iteration if we had errors
            if (xilsem_error){
                #ifdef USE_C_STRING
                    const auto err_string = "has error\n";
                    fprintf(stderr, err_string);
                    fprintf(stdout, err_string);
                #else
                    std::string err_string = "has error";
                    std::cerr << err_string << std::endl;
                    std::cout << err_string << std::endl;
                #endif
                //goto RESET_SCRIPT;
                reset_script = true;
            }

            if (!reset_script){
                if (current_warmup_iterations >= expected_warmup_iterations){
                    worker.open_beam();
                }

                int* inputs = inputs_ptr + (input_index * settings::input_size);
                int* golden = golden_ptr + (input_index * settings::golden_size);
                timer.tic();
                worker.start_iteration();
                logger.start_iteration();
                aie_benchmark::InferenceResult result = benchmark.run_inference(inputs);
                logger.end_iteration();
                worker.end_iteration();
                timer.toc();
                iter_kernel_time += timer.diff_time();

                xilsem_error = false;
                timer.tic();
                xilsem_error = worker.xilsem_helper.check_stats_post_iteration(log_xilsem_iteration);
                timer.toc();

                if (xilsem_error){
                    worker.close_beam();
                    reset_script = true;
                }

                log_xilsem_iteration = log_xilsem_iteration | xilsem_error;

                if (log_xilsem_iteration){
                    { // start PERF logging xilsem post-check

                    #ifdef USE_C_STRING
                        SString perf_xilsem_post_check_str;
                        sprintf(
                            perf_xilsem_post_check_str.string,
                            "xilsem_post_iter_check:%s",
                            timer.diff_time_str().string
                        );
                    #else
                        std::string perf_xilsem_post_check_str = "xilsem_post_iter_check:" + timer.diff_time_str();
                    #endif

                    logger.perf(perf_xilsem_post_check_str);

                    #ifdef TERMINAL_LOGGING
                        #ifdef USE_C_STRING
                            SString term_perf_xilsem_post_check_str;
                            sprintf(
                                term_perf_xilsem_post_check_str.string,
                                "XilSEM post-iteration check took %s",
                                timer.diff_time_str().string
                            );
                        #else
                            std::string term_perf_xilsem_post_check_str = "XilSEM post-iteration check took " + timer.diff_time_str();
                        #endif
                        terminal_logger.perf(term_perf_xilsem_post_check_str);
                    #endif

                    } // end PERF logging xilsem post-check
                }

                xilsem_critical_error = xilsem_error ? worker.xilsem_helper.is_critical_error() : false;

                if (xilsem_critical_error){
                    worker.close_beam();
                    logger.warning("XilSEM critical_error");
                }

                iteration_err = false;

                #ifdef SIMULATE_SDCS
                    float rng = static_cast <float> (rand() / static_cast <float> (RAND_MAX));
                    if (rng <= SDC_CHANCE){
                        result.output[1] += 1;
                    }
                #endif
                
                timer.tic();
                iteration_err = aie_benchmark::has_error(
                    settings::golden_size,
                    result.output,
                    golden,
                    logger,
                    worker,
                    input_index,
                    total_iterations
                );
                timer.toc();
                iter_compare_time += timer.diff_time();
            
                if (iteration_err) {
                    worker.close_beam();
                    reset_script = true;
                    iter_error_count++;
                    total_errors++;
                    #ifdef TERMINAL_LOGGING
                        #ifdef USE_C_STRING
                            SString term_iteration_error_str;
                            sprintf(
                                term_iteration_error_str.string,
                                "Error detected at iteration %d image %d",
                                total_iterations,
                                input_index
                            );
                        #else
                            std::string term_iteration_error_str = "Error detected at iteration " + std::to_string(it) +
                                " image " + std::to_string(input_index);
                        #endif
                        terminal_logger.error(term_iteration_error_str);
                    #endif
                } // end if err

                total_iterations++;
                current_warmup_iterations++;
            }

            if (reset_script){
            //RESET_SCRIPT:
            
                /*
                // destroy everything just to be sure
                timer.tic();
                delete &benchmark;
                timer.toc();

                logger.perf("destroyed_object:model destroy_time:" + timer.diff_time_str());

                #ifdef TERMINAL_LOGGING
                    terminal_logger.perf("Model destroyed in " + timer.diff_time_str());
                #endif
                */

                timer.tic();
                free(inputs_ptr);
                free(golden_ptr);
                timer.toc();

                {  // start PERF logging data destroying

                #ifdef USE_C_STRING
                    SString perf_destroy_data_string;
                    sprintf(
                        perf_destroy_data_string.string,
                        "destroyed_object:data destroy_time:%s",
                        timer.diff_time_str().string
                    );
                #else
                    std::string perf_destroy_data_string = "destroyed_object:data destroy_time:" + timer.diff_time_str();
                #endif

                logger.perf(perf_destroy_data_string);

                #ifdef TERMINAL_LOGGING
                    #ifdef USE_C_STRING
                        SString term_perf_destroy_data_string;
                        sprintf(
                            term_perf_destroy_data_string.string,
                            "Data destroyed in %s",
                            timer.diff_time_str().string
                        );
                    #else
                        std::string term_perf_destroy_data_string = "Data destroyed in " + timer.diff_time_str();
                    #endif
                    terminal_logger.perf(term_perf_destroy_data_string);
                #endif

                }  // end PERF logging data destroying

                // now load everything again

                timer.tic();
                benchmark = aie_benchmark::load_model();
                timer.toc();

                {  // start PERF logging model loading

                #ifdef USE_C_STRING
                    SString perf_load_model_string;
                    sprintf(
                        perf_load_model_string.string,
                        "loaded_object:model load_time:%s",
                        timer.diff_time_str().string
                    );
                #else
                    std::string perf_load_model_string = "loaded_object:model load_time:" + timer.diff_time_str();
                #endif

                logger.perf(perf_load_model_string);

                #ifdef TERMINAL_LOGGING
                    #ifdef USE_C_STRING
                        SString term_perf_load_model_string;
                        sprintf(
                            term_perf_load_model_string.string,
                            "Model loaded in %s",
                            timer.diff_time_str().string
                        );
                    #else
                        std::string term_perf_load_model_string = "Model loaded in " + timer.diff_time_str();
                    #endif
                    terminal_logger.perf(term_perf_load_model_string);
                #endif

                }  // end PERF logging model loading

                timer.tic(); // tic data loading
                int res = aie_benchmark::load_input_data(&inputs_ptr);
                if (res != RETURN_SUCCESS){
                    #ifdef USE_C_STRING
                        SString err_string;
                        sprintf(
                            err_string.string,
                            "Error loading input data: %d\n",
                            res
                        );
                        fprintf(stderr, err_string.string);
                        fprintf(stdout, err_string.string);
                    #else
                        auto err_string = "Error loading input data: ";
                        std::cerr << err_string << res << std::endl;
                        std::cout << err_string << res << std::endl;
                    #endif
                    return(-1);
                }

                res = aie_benchmark::load_golden(&golden_ptr);
                if (res != RETURN_SUCCESS){
                    #ifdef USE_C_STRING
                        SString err_string;
                        sprintf(
                            err_string.string,
                            "Error loading golden data: %d\n",
                            res
                        );
                        fprintf(stderr, err_string.string);
                        fprintf(stdout, err_string.string);
                    #else
                        auto err_string = "Error loading golden data: ";
                        std::cerr << err_string << res << std::endl;
                        std::cout << err_string << res << std::endl;
                    #endif
                    return(-1);
                }
                timer.toc(); // toc data loading

                {  // start PERF logging data loading

                #ifdef USE_C_STRING
                    SString perf_load_data_string;
                    sprintf(
                        perf_load_data_string.string,
                        "loaded_object:data load_time:%s",
                        timer.diff_time_str().string
                    );
                #else
                    std::string perf_load_data_string = "loaded_object:data load_time:" + timer.diff_time_str();
                #endif

                logger.perf(perf_load_data_string);

                #ifdef TERMINAL_LOGGING
                    #ifdef USE_C_STRING
                        SString term_perf_load_data_string;
                        sprintf(
                            term_perf_load_data_string.string,
                            "Model loaded in %s",
                            timer.diff_time_str().string
                        );
                    #else
                        std::string term_perf_load_data_string = "Data loaded in " + timer.diff_time_str();
                    #endif
                    terminal_logger.perf(term_perf_load_data_string);
                #endif

                } // end PERF logging data loading

                // reset flags/counters
                current_warmup_iterations = 0;
                reset_script = false;
            }
                
        } // end for input loop

        #ifdef TERMINAL_LOGGING
            #ifdef USE_C_STRING
                SString terminal_full_iteration_str;

                sprintf(
                    terminal_full_iteration_str.string,
                    "Iteration %d kernel_time=" DOUBLE_FORMAT " compare_time=" DOUBLE_FORMAT " errors=%d",
                    it,
                    iter_kernel_time,
                    iter_compare_time,
                    iter_error_count
                );
            #else
                std::ostringstream oss;

                oss << "Iteration " << it
                    << " kernel_time=" << iter_kernel_time
                    << " compare_time=" << iter_compare_time
                    << " errors=" << iter_error_count;

                std::string terminal_full_iteration_str = oss.str();
            #endif
            terminal_logger.debug(terminal_full_iteration_str);
        #endif // end TERMINAL_LOGGING

        

    } // end for iteration (all inputs once) loop

    // this is useless anyway
    //logger.info("Finished. Total iterations=" + std::to_string(total_iterations) +
    //            ", total errors=" + std::to_string(total_errors));

    return 0;
}
