#pragma once

// Xilinx imports
#include "adf/new_frontend/types.h"
#include "xil_cache.h"
#include "xil_io.h"
#include "xparameters.h"
//#include "aie_graph.hpp" // to update in newer versions of the benchmark

#include "kernels.h"
#include <adf.h>
#include "project.h"

#include "settings.hpp"
#include "logger.hpp"
#include "common.hpp"

namespace aie_graph_control{
    typedef simpleGraph AIEGraph;
    void run_kernel(BenchmarkInput* input_data, BenchmarkOutput* output_data, Logger &logger);
};