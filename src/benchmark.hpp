#ifndef BENCHMARK
#define BENCHMARK

// NG in bare-metal
//#include <vector>

#include "logger.hpp"
#include "worker.hpp"
#include "const.hpp"
#include "common.hpp"

namespace aie_benchmark{
    class InferenceResult{
    public:
        // vectors are NG in bare-metal
        // float is supported(ish), but most kernels use int
        int *output;
        bool inference_error;

        // constructor
        InferenceResult(
            int *output,
            bool inference_error
        ):
            output(output),
            inference_error(inference_error)
        { }
    };


    // unsure if class or namespace is best here
    class Benchmark{
    public:
        InferenceResult run_inference(int *input_data);
    };


    int load_input_data(int32_t** input_data);
    int load_golden(int32_t** golden_data);
    Benchmark load_model();
    bool has_error(
        int num_elem,
        const int* output,
        const int* golden,
        Logger &logger,
        Worker &worker,
        int input_index,
        int iteration
    );
};



#endif // BENCHMARK