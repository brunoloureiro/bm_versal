#pragma once

#include "common.hpp"

#define BAREMETAL

#ifdef USE_C_STRING
    #include "b_string.hpp"
#else
    #include <string>
#endif

namespace cips {
    #ifdef USE_C_STRING
        SString get_performance_metrics();
    #else
        std::string get_performance_metrics();
    #endif
};