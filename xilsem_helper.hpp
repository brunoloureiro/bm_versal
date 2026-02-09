#pragma once

#include "logger.hpp"
#include "settings.hpp"
#include "xilsem_ipi.hpp"

class XilSEMHelper {
public:
    bool check_stats_pre_iteration(bool log_stats=true);
    bool check_stats_post_iteration(bool log_stats=true);
    bool is_critical_error();
    Logger &logger;
    XilSEMIPI &ipi_instance;
    XilSEMHelper(Logger &external_logger, XilSEMIPI &xil_ipi): logger(external_logger), ipi_instance(xil_ipi) {}

private:
    int max_iters_after_error = settings::max_iterations_after_xilsem_error;
    XilSEMErrorCount last_err_count = {
        .correctable_errors = 0,
        .uncorrectable_errors = 0,
        .crc_errors = 0,
        .internal_errors = 0,
    };
    bool shutting_down = false;
    int iters_since_error = 0;
    void log_current_stats(bool old_stats, bool has_error, bool pre_iter_check);
    bool check_stats(bool log_stats, bool pre_iter_check);
    int curr_iter = 0;
};