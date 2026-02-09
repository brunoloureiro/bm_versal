#include "cips_helper.hpp"

namespace cips {
    #ifdef USE_C_STRING
        SString get_performance_metrics(){
            SString str;
            sprintf(
                str.string,
                "temperature:exploding"
            );

            return str;
        }
    #else
        std::string get_performance_metrics(){
            return "temperature:exploding";
        }
    #endif
};

