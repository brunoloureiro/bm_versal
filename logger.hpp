#pragma once

#include "common.hpp"

#ifdef USE_C_STRING
    #include "logger_bm.hpp"
#else
    #include "logger_string.hpp"
#endif