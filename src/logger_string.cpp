#include "logger_string.hpp"
#include "timer.hpp"

#ifndef USE_C_STRING

#include <string>
#include <chrono>
#include <iostream>
#include <sstream>

//auto float_output_format = std::scientific;
auto float_output_format = std::fixed;

inline std::string add_timestamp(std::string msg){
    return msg;
}

/* -------------------------- */
/*   Basic LogHelper stuff    */
/* -------------------------- */

// TO-DO
// start_log_file() should not have to read params/settings itself
// it should just receive a string with the settings, and then put the rest together (timestamp, file, etc.)
void Logger::start_log_file() {
        // Create the file name
        const auto now = std::chrono::system_clock::now();
        const auto in_time_t = std::chrono::system_clock::to_time_t(now);

        // these should be function parameters, but we read hard-coded values from settings.hpp
        std::string benchmark_name = settings::benchmark_name;

        std::stringstream ss;
        // log example: 2021_11_15_22_08_25_cuda_trip_half_lava_ECC_OFF_fernando.log
        const auto date_fmt = "%Y_%m_%d_%H_%M_%S";
        //ss << std::put_time(std::localtime(&in_time_t), date_fmt);
        ss << std::localtime(&in_time_t);
        auto ecc_str = "OFF";
        bool is_ecc_enabled = settings::ecc_status;
        if (is_ecc_enabled) {
            ecc_str = "ON";
        }
        std::string host = settings::host_name;

        auto log_file_path = ss.str() + "_" + benchmark_name + "_ECC_" + ecc_str + "_" + host + ".log";

        logging_channel.send("#LOGFILE " + log_file_path);

        std::string test_info = settings::test_info;
        logging_channel.send("#HEADER " + test_info);
        ss.str("");
        //ss << std::put_time(std::localtime(&in_time_t), "#BEGIN Y:%Y M:%m D:%d Time:%H:%M:%S");
        ss << "#BEGIN " << std::localtime(&in_time_t);
        logging_channel.send(ss.str());
}

void Logger::end_log_file() {
    logging_channel.send("#END");
        
    total_kernel_errors = 0;
    iteration_number = 0;
    acc_kernel_time = 0;
}

void Logger::start_iteration() {
    kernel_timer.tic();
}

void Logger::end_iteration() {
    kernel_timer.toc();

    double kernel_time = kernel_timer.diff_time();
    acc_kernel_time += kernel_time;

    if (iteration_number % log_every == 0) {
        std::ostringstream output;
            // Decimal places for the precision, 7 places
            output.precision(7);
            output << "#IT " << iteration_number
                    << float_output_format
                    << " KerTime:" << kernel_time
                    << " AccTime:" << acc_kernel_time;
                    //<< std::endl;
            logging_channel.send(output.str());
    }
    iteration_number++;
}

void Logger::error_count(size_t kernel_errors) {
    // mostly Fernando's code from libLogHelper
    // https://github.com/radhelper/libLogHelper/blob/388359a732f00e36f17702914c2297de1e1bfa9b/src/log_helper.cpp
     
    if (kernel_errors > 0) {
        total_kernel_errors += kernel_errors;
        //"#SDC Ite:%lu KerTime:%f AccTime:%f KerErr:%lu AccErr:%lu\n",
        std::ostringstream output;
        // Decimal places for the precision, 7 places
        output.precision(7);

        double kernel_time = kernel_timer.diff_time();

        output << "#SDC Ite:" << iteration_number
                << float_output_format
                << " KerTime:" << kernel_time
                << " AccTime:" << acc_kernel_time
                << " KerErr:" << kernel_errors
                << " AccErr:" << total_kernel_errors;
                //<< std::endl;

        logging_channel.send(output.str());

        // "#ABORT amount of errors equals of the last iteration\n");
        if (kernel_errors == last_iter_with_errors &&
            last_iter_with_errors + 1 == iteration_number &&
            terminate_on_consecutive_errors) {
            const std::string abort_error = "#ABORT amount of errors equals of the last iteration\n";

            logging_channel.send(abort_error);

            end_log_file();

            THROW_EXCEPTION(abort_error);
        }

        // "#ABORT too many errors per iteration\n");
        if (kernel_errors > max_errors_per_iteration) {
            const std::string abort_error = "#ABORT too many errors per iteration";
            end_log_file();
            THROW_EXCEPTION(abort_error);
        }

        last_iter_with_errors = kernel_errors;
        last_iter_with_errors = iteration_number;
    }
}

/* -------------------------- */
/* Python-like logger wrapper */
/* -------------------------- */


void Logger::info(const std::string msg) {
    std::string formatted_string = add_timestamp(msg);
    log_info_detail(formatted_string);
}

void Logger::warning(const std::string msg) {
    std::string formatted_string = add_timestamp("WARNING " + msg);
    log_info_detail(formatted_string);
}

void Logger::error(const std::string msg) {
    std::string formatted_string = add_timestamp(msg);
    log_error_detail(formatted_string);
}

void Logger::debug(const std::string msg) {
    std::string formatted_string = add_timestamp("DEBUG " + msg);
    log_info_detail(formatted_string);
}

void Logger::perf(const std::string msg) {
    std::string formatted_string = add_timestamp("PERF " + msg);
    log_info_detail(formatted_string);
}

#endif // not BAREMETAL