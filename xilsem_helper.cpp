#include "xilsem_helper.hpp"
#include "logger.hpp"

void XilSEMHelper::log_current_stats(bool old_stats, bool has_error, bool pre_iter_check){
    // CBA implement the C-string thing since I will remove it soon anyway
    std::ostringstream info_message;
    if (pre_iter_check){
        info_message << "check:pre_iteration";
    }else{
        info_message << "check:post_iteration";
    }

    info_message << " iter:" << curr_iter;

    if (has_error){
        info_message << " error_in_iteration:true";
    }else{
        info_message << " error_in_iteration:false";
    }

    if (old_stats){
        info_message << " current_stats:false";
    }else{
        info_message << " current_stats:true";
    }

    info_message << " correctable_errors:" << last_err_count.correctable_errors
            <<  " uncorrectable_errors:" << last_err_count.uncorrectable_errors
            <<  " crc_errors:" << last_err_count.crc_errors
            <<  " internal_errors:" << last_err_count.internal_errors;
    logger.info(info_message.str());
}

bool XilSEMHelper::check_stats(bool log_stats, bool pre_iter_check){
    XilSEMErrorCount curr_err_count = ipi_instance.get_error_count();
    bool has_error = (
        curr_err_count.correctable_errors != last_err_count.correctable_errors ||
        curr_err_count.uncorrectable_errors != last_err_count.uncorrectable_errors ||
        curr_err_count.crc_errors != last_err_count.crc_errors ||
        curr_err_count.internal_errors != last_err_count.internal_errors
    );

    bool crit_error = (
        curr_err_count.uncorrectable_errors != last_err_count.uncorrectable_errors ||
        curr_err_count.crc_errors != last_err_count.crc_errors ||
        curr_err_count.internal_errors != last_err_count.internal_errors
    );

    // it is fine to not update if there were no changes (has_error == changed)
    if (log_stats || has_error){
        // log previous stats
        bool old_stats = true;
        log_current_stats(old_stats, has_error, pre_iter_check);

        // update and log current stats
        last_err_count = curr_err_count;
        old_stats = false;
        log_current_stats(old_stats, has_error, pre_iter_check);
    }

    if (crit_error){
        // was not already in shut-down state
        if (!shutting_down){
            shutting_down = true;
        }
    }

    return has_error;
}

bool XilSEMHelper::check_stats_pre_iteration(bool log_stats){
    bool pre_iter_check = true;
    return check_stats(log_stats, pre_iter_check);
}

bool XilSEMHelper::check_stats_post_iteration(bool log_stats){
    bool pre_iter_check = false;
    bool has_error = check_stats(log_stats, pre_iter_check);

    if (shutting_down){
        iters_since_error++;
    }

    curr_iter++;

    return has_error;
}

bool XilSEMHelper::is_critical_error(){
    if (shutting_down){
        if (max_iters_after_error >= 0 && iters_since_error > max_iters_after_error){
            return true;
        }else{
            return false;
        }
    }else{
        return false;
    }
}