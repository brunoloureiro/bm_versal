#pragma once

// NG in bare-metal
//#include <vector>

#include "logger.hpp"
#include "worker.hpp"
#include "const.hpp"
#include "common.hpp"
#include "aie_graph_control.hpp"


namespace aie_benchmark{
    struct InferenceResult{
        // vectors are NG in bare-metal
        // float is supported(ish), but most kernels use int
        BenchmarkOutput* output;
        bool inference_error;
    };


    // unsure if class or namespace is best here
    class Benchmark{
    public:
        InferenceResult run_inference(BenchmarkInput* input_data);
        BenchmarkInput* load_input_data();
        BenchmarkOutput* load_golden();
        bool has_error(
            int num_elem,
            const BenchmarkOutput* output,
            const BenchmarkOutput* golden,
            int input_index,
            int iteration
        );
        Benchmark(Logger &external_logger, Worker &dut_worker): logger(external_logger), worker(dut_worker) { }
        //~Benchmark() {} // destructor to-do
    private:
        Logger &logger;
        Worker &worker;
        const int static input_size = settings::input_count * settings::input_size;
        BenchmarkInput input_data[input_size];
        const int static golden_size = settings::output_count * settings::golden_size;
        BenchmarkOutput golden_data[golden_size];
        const int static output_length = settings::golden_size;
        BenchmarkOutput output_data[output_length];
    };
};