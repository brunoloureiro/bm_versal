#include "aie_graph_control.hpp"

namespace aie_graph_control{
    namespace{
        bool first_iteration = true;

        #define MM2S_BASE XPAR_XMM2S_0_BASEADDR
        #define S2MM_BASE XPAR_XS2MM_0_BASEADDR

        #define MEM_OFFSET 0x10
        #define SIZE_OFFSET 0x1C
        #define CTRL_OFFSET 0x0

        #define BASE_INPUT_SIZE 32
        #define BASE_OUTPUT_SIZE 32

        #define OK_STATUS 0

        #define STOP_PL_KERNEL 0
        #define START_PL_KERNEL 1
        #define CONTINUE_PL_KERNEL 16+1

        #define S2MM_OUTPUT_READY 6

        const int cycles_per_run = settings::aie_cycles_per_iteration;
        const int max_cycles_wait = cycles_per_run * settings::aie_max_wait_cycles_multiplier;

        AIEGraph graph;

        void disable_pl_kernels(Logger &logger){
            uint32_t mm2s_ctrl = Xil_In32(MM2S_BASE + CTRL_OFFSET); // reading it just to clear COR bits
            uint32_t s2mm_ctrl = Xil_In32(S2MM_BASE + CTRL_OFFSET); // reading it just to clear COR bits

            Xil_Out32(MM2S_BASE + CTRL_OFFSET, STOP_PL_KERNEL);
            Xil_Out32(S2MM_BASE + CTRL_OFFSET, STOP_PL_KERNEL);
        }

        void init_pl_kernels(BenchmarkInput* input_buffer, BenchmarkOutput* output_buffer, Logger &logger){
            uint64_t input_buffer_ptr = (uint64_t)input_buffer;
	        uint64_t output_buffer_ptr = (uint64_t)output_buffer;

            // Memory is 64-bit wide in one side (PL), but 32-bit wide on the other (AIE, PS)
            // So we write a 32-bit value, and zero the rest just to be sure
            Xil_Out32(MM2S_BASE + MEM_OFFSET, (uint32_t) input_buffer_ptr);
            Xil_Out32(MM2S_BASE + MEM_OFFSET + 4, 0);

            // The PL kernels move data in multiples of a base size (32)
            // In this case, we want to use more inputs than that, so we need multiple cycles
            int input_size = BASE_INPUT_SIZE * settings::aie_graph_input_multiplier;
            Xil_Out32(MM2S_BASE + SIZE_OFFSET, input_size);

            // Update the control flags accordingly
            uint32_t mm2s_ctrl = Xil_In32(MM2S_BASE + CTRL_OFFSET); // reading it just to clear COR bits
            if (first_iteration){
                Xil_Out32(MM2S_BASE + CTRL_OFFSET, START_PL_KERNEL);
            }else{
                Xil_Out32(MM2S_BASE + CTRL_OFFSET, CONTINUE_PL_KERNEL);
            }

            // same logic as above for the S2MM kernel
            
            // setting buffer
            Xil_Out32(S2MM_BASE + MEM_OFFSET, (uint32_t) output_buffer_ptr);
            Xil_Out32(S2MM_BASE + MEM_OFFSET + 4, 0);

            // setting size of the buffer
            int output_size = BASE_INPUT_SIZE * settings::aie_graph_output_multiplier;
            Xil_Out32(S2MM_BASE + SIZE_OFFSET, output_size);

            // control flags
            uint32_t s2mm_ctrl = Xil_In32(S2MM_BASE + CTRL_OFFSET); // reading it just to clear COR bits
            if (first_iteration){
                Xil_Out32(S2MM_BASE + CTRL_OFFSET, START_PL_KERNEL);
            }else{
                Xil_Out32(S2MM_BASE + CTRL_OFFSET, CONTINUE_PL_KERNEL);
            }
        }

        bool check_output(int max_checks){
            bool output_ready = false;
            int checks = 1;
            while(!output_ready) {
                printf("Checking output, check #%d\n",checks);
                uint32_t v = Xil_In32(S2MM_BASE + CTRL_OFFSET);
                checks++;
                if(v & S2MM_OUTPUT_READY) {
                    output_ready = true;
                }
                else{
                    if (max_checks > 0 && checks >= max_checks){
                        break;
                    }else{
                        common::usleep(50);
                    }
                } 
            }
            return output_ready;
        }

        void wait_for_graph(Logger &logger){
            graph.wait();
            bool finished_ok = false;
            finished_ok = check_output(-1); // starting with perma-blocking wait, just to make sure it works
            // finished_ok = check_output(max_cycles_wait); // might be interesting to have a max wait time

            if (!finished_ok){
                logger.error("AIE graph timed out.");
                throw std::runtime_error("AIE graph timeout");
            }
        }
    }

    void run_kernel(BenchmarkInput* input_data, BenchmarkInput* output_data, Logger &logger){
        // not a big fan of passing the same parameter to everything
        // but this does not make the most sense as a class...
        //  -- update: actually, it does make sense as a class
        //     but you need to keep track of the different addresses
        //     for each kernel/graph.
        //     TODO: make it into a class (maybe)

        if (first_iteration){
            Xil_DCacheDisable();
            graph.init();
        }

        disable_pl_kernels(logger);

        init_pl_kernels(input_data, output_data, logger);

        graph.run(cycles_per_run);

        wait_for_graph(logger);

        first_iteration = false;
    }
};