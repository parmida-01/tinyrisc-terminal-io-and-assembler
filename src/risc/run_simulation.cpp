#include <systemc>
#include <systemc.h>
#include "result.h"
#include <cstring>
#include "tinyRISC.hpp"
#include <map>
using namespace sc_core;

// transfer instruction from buffer to map
void loadInstructions(std::map<uint32_t, uint32_t> &initialMemory, uint32_t *instructions)
{
    int instrLength = instructions[0];
    // std::cout << "L instr: " << instrLength << std::endl;
    uint32_t startAddress = 0x1000;
    for (int a = 0; a < instrLength; a++)
    {
        initialMemory[startAddress + (a * 4)] = instructions[a + 1];
        //std::cout << startAddress + (a * 4) << " : " << instructions[a + 1] << std::endl;
    }
}

struct Result run_simulation(
    uint32_t cycles,
    const char *tracefile,
    uint32_t *instructions,
    char terminalToStdout,
    uint32_t latency)
{
    // load instructions from array to map
    std::map<uint32_t, uint32_t> initialMemory;
    loadInstructions(initialMemory, instructions);

    // run simulation
    //  initialize tinyRISC
    uint32_t period = 1;
    TINY_RISC risc("risc", initialMemory, period, terminalToStdout, latency);
    sc_signal<bool> reset;
    reset.write(false);
    risc.reset(reset);

    // initialize tracefile when one exists
    sc_trace_file *trace = nullptr;
    if (tracefile != nullptr)
    {

        trace = sc_create_vcd_trace_file(tracefile);

        sc_trace(trace, reset, "reset");
        sc_trace(trace, risc.pc_enable_cu, "pc_enable");
        sc_trace(trace, risc.cu_r_mm, "read_memory");
        sc_trace(trace, risc.cu_w_mm, "write_memory");
        sc_trace(trace, risc.muxWMT_w_terminal, "muxWMT_w_terminal");
        sc_trace(trace, risc.terminal_ready , "Terminal ready");
        sc_trace(trace, risc.cu_select_muxReg , "ALU source");
    }

    sc_start((int)cycles, SC_NS);

    if (tracefile != nullptr)
    {
        sc_close_vcd_trace_file(trace);
    }

    // read results of tiny risc inner performance analyse
    uint32_t run_cycles = risc.get_cycle_counter();
    uint32_t outs = risc.get_end_counter();

    // analyse outputs : latency bloking and Instructions per Cycle
    std::cout<<"Cycles blocked by io in memory: " << risc.getMemoryIOBlocking()<<std::endl;
    std::cout<<"Cycles blocked by io in terminal: " << risc.getTerminalIOBlocking()<<std::endl;
    std::cout<<"Cycles blocked in total: " << risc.getCuIOBlocking()<<std::endl;
    std::cout<<std::endl;
    std::cout<<"Instructions used in program: " << risc.getInstrCounter()<<std::endl;
    std::cout<<std::endl;

    // mallocate mamory for output
    std::vector<char> terminal_output = risc.get_output();
    size_t output_size = terminal_output.size();

    char *output = nullptr;
    if (output_size > 0)
    {
        output = (char *)malloc(output_size * sizeof(char));
        std::memcpy(output, terminal_output.data(), output_size);
    }

    struct Result result = {run_cycles, output, outs};
    return result;
}

int sc_main(int argc, char *argv[])
{
    std::cout << "This method should not be accessed. Something went wrong!" << std::endl;
    return 1;
}