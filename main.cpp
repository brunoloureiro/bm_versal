#include "timer.hpp"
#include "terminal_logger.hpp"
#include "logger.hpp"
#include "settings.hpp"
#include "xilsem_helper.hpp"
#include "xilsem_ipi.hpp"
#include "benchmark.hpp"
#include "worker.hpp"
#include "const.hpp"
#include "common.hpp"

#ifdef USE_C_STRING

#include "b_string.hpp"
extern "C" {
    #include <stdio.h>
    #include <stdlib.h>
}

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

#ifdef SIMULATE_SDCS
    #include <random>

    #define SDC_CHANCE 1e-1
#endif

int main() {
    // wait a bit for the PLM stuff to finish printing.
    common::usleep(50);

    Logger logger = Logger();

    logger.start_log_file();

    // could not figure out how to cascade-initialize everything through worker,
    //  had to do it the dumb way.
    XilSEMIPI xil_ipi = XilSEMIPI(logger);
    XilSEMHelper xil_helper = XilSEMHelper(logger, xil_ipi);
    Worker worker = Worker(logger, xil_helper);

    bool same_ipi = &xil_ipi == &(xil_helper.ipi_instance);
    bool same_helper = &xil_helper == &(worker.xilsem_helper);
    bool same_logger_worker = &logger == &(worker.logger);
    bool same_logger_helper = &logger == &(xil_helper.logger);
    bool same_logger_ipi = &logger == &(xil_ipi.logger);

    std::ostringstream debug_message;
    debug_message << "same_ipi:" << same_ipi
        << " same_helper:" << same_helper
        << " same_logger_worker:" << same_logger_worker
        << " same_logger_helper:" << same_logger_helper
        << " same_logger_ipi:" << same_logger_ipi;

    logger.debug(debug_message.str());

    // ensure that the beam is closed while setting up
    worker.close_beam();

    xil_ipi.init_ipi();

    #ifdef TERMINAL_LOGGING
        TerminalLogger terminal_logger = TerminalLogger();
    #endif

    Timer timer;
    timer.tic();
    aie_benchmark::Benchmark benchmark = aie_benchmark::Benchmark(logger, worker);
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

    BenchmarkInput* inputs_ptr;
    BenchmarkOutput* golden_ptr;

    timer.tic(); // tic data loading
    inputs_ptr = benchmark.load_input_data();

    golden_ptr = benchmark.load_golden();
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

#ifdef ENABLE_XILSEM_INJECTIONS
    /*
    // Injection 1: correctable error before check
    // Injection 2: correctable error after check
    // Injection 3: correctable error during benchmark
        ^^^^^^^ These just double-check that correctable errors aren't any issue

    // Injection 4: some form of uncorrectable error (different executions)
    //    case 1: uncorrectable error before check
    //    case 2: uncorrectable error after check
    //    case 3: uncorrectable error during check
    //    case 4: CRC error before check
    //    case 5: CRC error after check
    //    case 6: CRC error during check
        ^^^^^^^ These check that we are correctly handling uncorrectable errors
                    i.e., start the counter for iterations, and then stop

    // Injection 5: correctable error (anywhere is fine, probably)
        ^^^^^^^ This double-checks that correctable errors during the shutdown sequence do not break anything
    
    // Injection 6: Uncorrectable error (again, anywhere)
        case 1: do not inject this
        case 2: actually inject it
        
        ^^^^^^^ This double-checks that uncorrectable errors during the shutdown sequence do not break anything
                  but it is also worth testing without this so that we validate that the setup shuts down after 1 error

    */
   #define XILSEM_INJECTION_4_CASE 1
   #define XILSEM_INJECTION_6_CASE 1
    int injection_count = 0;
#endif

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

        #ifdef ENABLE_XILSEM_INJECTIONS
            // Inject a correctable error in iteration 3
            if (total_iterations == 3 && injection_count == 0){
                logger.debug("Attempting to inject correctable error (injection #1)");
                xil_ipi.inject_correctable_error();
                injection_count++;
            }
            // Inject an uncorrectable error in iteration 20
            // (after three previous injections)    
            else if (total_iterations == 20 && injection_count == 3){
                std::ostringstream info_message;
                info_message << "Attempting to inject error (injection #4) (uncorrectable), case " << XILSEM_INJECTION_4_CASE;
                logger.debug(info_message.str());
                if (XILSEM_INJECTION_4_CASE == 1){
                    xil_ipi.inject_uncorrectable_error();
                    injection_count++;
                }else if (XILSEM_INJECTION_4_CASE == 4){
                    xil_ipi.inject_crc_error();
                    injection_count++;
                }else{
                    std::ostringstream error_message;
                    error_message << "Injection failed: invalid case for injection #4: " << XILSEM_INJECTION_4_CASE;
                    logger.error(error_message.str());
                }
            }
        #endif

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

                BenchmarkInput* inputs = inputs_ptr + (input_index * settings::input_size);
                BenchmarkOutput* golden = golden_ptr + (input_index * settings::golden_size);
            #ifdef ENABLE_XILSEM_INJECTIONS
                // Inject a correctable error in iteration 7
                // (after two previous injections)
                if (total_iterations == 13 && injection_count == 2){
                    logger.debug("Attempting to inject correctable error (injection #3)");
                    xil_ipi.inject_correctable_error();
                    injection_count++;
                }
                // Inject an uncorrectable error in iteration 20
                // (after three previous injections)    
                else if (total_iterations == 20 && injection_count == 3){
                    std::ostringstream info_message;
                    info_message << "Attempting to inject error (injection #4) (uncorrectable), case " << XILSEM_INJECTION_4_CASE;
                    logger.debug(info_message.str());
                    if (XILSEM_INJECTION_4_CASE == 3){
                        xil_ipi.inject_uncorrectable_error();
                        injection_count++;
                    }else if (XILSEM_INJECTION_4_CASE == 6){
                        xil_ipi.inject_crc_error();
                        injection_count++;
                    }else{
                        std::ostringstream error_message;
                        error_message << "Injection failed: invalid case for injection #4: " << XILSEM_INJECTION_4_CASE;
                        logger.error(error_message.str());
                    }
                }
            #endif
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

            #ifdef ENABLE_XILSEM_INJECTIONS
                // Inject a correctable error in iteration 7
                // (after one previous injection)
                if (total_iterations == 7 && injection_count == 1){
                    logger.debug("Attempting to inject correctable error (injection #2)");
                    xil_ipi.inject_correctable_error();
                    injection_count++;
                }
                // Inject an uncorrectable error in iteration 20
                // (after three previous injections)    
                else if (total_iterations == 20 && injection_count == 3){
                    std::ostringstream info_message;
                    info_message << "Attempting to inject error (injection #4) (uncorrectable), case " << XILSEM_INJECTION_4_CASE;
                    logger.debug(info_message.str());
                    if (XILSEM_INJECTION_4_CASE == 2){
                        xil_ipi.inject_uncorrectable_error();
                        injection_count++;
                    }else if (XILSEM_INJECTION_4_CASE == 5){
                        xil_ipi.inject_crc_error();
                        injection_count++;
                    }else{
                        std::ostringstream error_message;
                        error_message << "Injection failed: invalid case for injection #4: " << XILSEM_INJECTION_4_CASE;
                        logger.error(error_message.str());
                    }
                }
                // Inject a correctable error in iteration 21
                // (after four previous injections)
                else if (total_iterations == 21 && injection_count == 4){
                    logger.debug("Attempting to inject correctable error (injection #5)");
                    xil_ipi.inject_correctable_error();
                    injection_count++;
                }
                // Inject an uncorrectable error in iteration 22
                // (after five previous injections)    
                else if (total_iterations == 22 && injection_count == 5){
                    if (XILSEM_INJECTION_6_CASE != 1){
                        std::ostringstream info_message;
                        info_message << "Attempting to inject error #6 (uncorrectable), case " << XILSEM_INJECTION_6_CASE;
                        logger.debug(info_message.str());
                    }
                    if (XILSEM_INJECTION_6_CASE == 1){
                        // not actually injecting anything
                    }
                    else if (XILSEM_INJECTION_6_CASE == 2){
                        xil_ipi.inject_uncorrectable_error();
                        injection_count++;
                    }else if (XILSEM_INJECTION_6_CASE == 3){
                        xil_ipi.inject_crc_error();
                        injection_count++;
                    }else{
                        std::ostringstream error_message;
                        error_message << "Injection failed: invalid case for injection #6: " << XILSEM_INJECTION_6_CASE;
                        logger.error(error_message.str());
                    }
                }
            #endif

                iteration_err = false;

                #ifdef SIMULATE_SDCS
                    logger.debug("Injecting SDC...");
                    float rng = static_cast <float> (rand() / static_cast <float> (RAND_MAX));
                    if (rng <= SDC_CHANCE){
                        result.output[1] += 1;
                    }
                #endif
                
                timer.tic();
                iteration_err = benchmark.has_error(
                    settings::golden_size,
                    result.output,
                    golden,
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
                //free(inputs_ptr);
                //free(golden_ptr);
                //delete inputs_ptr;
                //delete golden_ptr;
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

                //timer.tic();
                //benchmark = aie_benchmark::Benchmark(logger, worker);
                //timer.toc();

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
                inputs_ptr = benchmark.load_input_data();

                golden_ptr = benchmark.load_golden();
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
