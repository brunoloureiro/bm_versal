#include "logger_bm.hpp"
#include "timer.hpp"

#ifdef USE_C_STRING

//auto float_output_format = std::scientific;

SString add_timestamp(SString &msg){
    SString updated_message;
    double curr_time = get_curr_time();
    sprintf(
        updated_message.string,
        "[" TIME_FORMAT "] %s",
        curr_time,
        msg.string
    );
    return updated_message;
}

/* -------------------------- */
/*   Basic LogHelper stuff    */
/* -------------------------- */

void Logger::start_log_file() {
        // Create the file name
        auto now = get_curr_time();

        // these should be function parameters, but we read hard-coded values from settings.hpp
        auto benchmark_name = settings::benchmark_name;

        // log example: 2021_11_15_22_08_25_cuda_trip_half_lava_ECC_OFF_fernando.log
        auto date_fmt = "%Y_%m_%d_%H_%M_%S";
        //ss << std::put_time(std::localtime(&in_time_t), date_fmt);


        auto ecc_str = "OFF";
        bool is_ecc_enabled = settings::ecc_status;
        if (is_ecc_enabled) {
            ecc_str = "ON";
        }
        auto host = settings::host_name;

        SString log_file_path;

        sprintf(
            log_file_path.string,
            "#LOGFILE " TIME_FORMAT "_%s_ECC_%s_%s.log",
            now,
            benchmark_name,
            ecc_str,
            host
        );

        logging_channel.send(log_file_path);

        auto test_info = TEST_INFO;
        SString header_str;
        sprintf(
            header_str.string,
            "#HEADER %s",
            test_info
        );
        logging_channel.send(header_str);

        SString begin_str;

        // TO-DO
        sprintf(
            begin_str.string,
            "#BEGIN " TIME_FORMAT,
            now
        );

        //ss << std::put_time(std::localtime(&in_time_t), "#BEGIN Y:%Y M:%m D:%d Time:%H:%M:%S");

        logging_channel.send(begin_str);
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
        SString output;
        sprintf(
            output.string,
            "#IT %d KerTime:" DOUBLE_FORMAT " AccTime:" DOUBLE_FORMAT,
            static_cast<int>(iteration_number),
            kernel_time,
            acc_kernel_time
        );
          
        logging_channel.send(output);
    }
    iteration_number++;
}

void Logger::error_count(size_t kernel_errors) {
    // mostly Fernando's code from libLogHelper
    // https://github.com/radhelper/libLogHelper/blob/388359a732f00e36f17702914c2297de1e1bfa9b/src/log_helper.cpp
     
    if (kernel_errors > 0) {
        total_kernel_errors += kernel_errors;
        //"#SDC Ite:%lu KerTime:%f AccTime:%f KerErr:%lu AccErr:%lu\n",
        SString output;

        double kernel_time = kernel_timer.diff_time();

        sprintf(
            output.string,
            "#SDC Ite:%d KerTime:" DOUBLE_FORMAT " AccTime:" DOUBLE_FORMAT "KerErr:%d AccErr:%d",
            static_cast<int>(iteration_number),
            kernel_time,
            acc_kernel_time,
            static_cast<int>(kernel_errors),
            static_cast<int>(total_kernel_errors)
        );
          
        logging_channel.send(output);

        // "#ABORT amount of errors equals of the last iteration\n");
        if (kernel_errors == last_iter_with_errors &&
            last_iter_with_errors + 1 == iteration_number &&
            terminate_on_consecutive_errors) {
            const auto abort_error = "#ABORT amount of errors equals of the last iteration\n";

            logging_channel.send(abort_error);

            end_log_file();

            THROW_EXCEPTION(abort_error);
        }

        // "#ABORT too many errors per iteration\n");
        if (kernel_errors > max_errors_per_iteration) {
            const auto abort_error = "#ABORT too many errors per iteration";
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

void Logger::log_info_detail(SString &msg){
    SString formatted_string;
    sprintf(
        formatted_string.string,
        "#INF %s",
        msg.string
    );
    logging_channel.send(formatted_string);
}

void Logger::log_error_detail(SString &msg){
    SString formatted_string;
    sprintf(
        formatted_string.string,
        "#ERR %s",
        msg.string
    );
    logging_channel.send(formatted_string);
}

void Logger::info(SString &msg) {
    SString formatted_string = add_timestamp(msg);
    log_info_detail(formatted_string);
}

void Logger::warning(SString &msg) {
    SString pre_string;
    sprintf(
        pre_string.string,
        "WARNING %s",
        msg.string
    );
    SString formatted_string = add_timestamp(pre_string);
    log_info_detail(formatted_string);
}

void Logger::error(SString &msg) {
    SString formatted_string = add_timestamp(msg);
    log_error_detail(formatted_string);
}

void Logger::debug(SString &msg) {
    SString pre_string;
    sprintf(
        pre_string.string,
        "DEBUG %s",
        msg.string
    );
    SString formatted_string = add_timestamp(pre_string);
    log_info_detail(formatted_string);
}

void Logger::perf(SString &msg) {
    SString pre_string;
    sprintf(
        pre_string.string,
        "PERF %s",
        msg.string
    );
    SString formatted_string = add_timestamp(pre_string);
    log_info_detail(formatted_string);
}

// TO-DO:
// probably optimize this. maybe memcpy?
inline SString sstring_from_char(const char* const msg){
    SString msg_string;
    sprintf(
        msg_string.string,
        "%s",
        msg
    );
    return msg_string;
}

void Logger::info(char* msg){
    SString m = sstring_from_char(msg);
    info(m);
}

void Logger::warning(char* msg){
    SString m = sstring_from_char(msg);
    warning(m);
}

void Logger::error(char* msg){
    SString m = sstring_from_char(msg);
    error(m);
}

void Logger::debug(char* msg){
    SString m = sstring_from_char(msg);
    debug(m);
}

void Logger::perf(char* msg){
    SString m = sstring_from_char(msg);
    perf(m);
}

#endif // not BAREMETAL