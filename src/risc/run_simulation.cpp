#include <systemc>
#include <systemc.h>
#include "result.h"
#include <cstring>
#include "tinyRISC.hpp"
#include "terminal.hpp" //um terminal zu testen
#include <iostream>     //um terminal zu testen
#include <map>
using namespace sc_core;
using namespace std; // um terminal zu testen

// helpers
void loadInstructions(std::map<uint32_t, uint32_t> &initialMemory, uint32_t *instructions)
{
    int instrLength = instructions[0];
    std::cout << "L instr: " << instrLength << std::endl;
    uint32_t startAddress = 0x1000;
    for (int a = 0; a < instrLength; a++)
    {
        initialMemory[startAddress + (a * 4)] = instructions[a + 1];
        std::cout << startAddress + (a * 4) << " : " << instructions[a + 1] << std::endl;
    }
}
//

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

    //run simulation
        // initialize tinyRISC
        uint32_t period = 1;
        TINY_RISC risc("risc", initialMemory, period, terminalToStdout, latency);
        sc_signal<bool> reset;
        reset.write(false);
        risc.reset(reset);
        

        // initialize tracefile when one exists
        sc_trace_file* trace = nullptr;
        if (tracefile != nullptr) {

            trace = sc_create_vcd_trace_file(tracefile);

            //sc_trace(trace, reset, "reset");
            sc_trace(trace, risc.pc_enable_cu, "pc_enable");
            //sc_trace(trace, risc.muxReg2_wdata_muxWdata, "muxReg2_wdata_muxWdata");
            sc_trace(trace, risc.cu_r_mm , "cu_r_mm");
            sc_trace(trace, risc.cu_w_mm , "cu_w_mm");
            //sc_trace(trace, risc.muxMemAddr_addr_mm, "muxMemAddr_addr_mm");
           // sc_trace(trace, risc.alu_ro_muxAluRo, "alu_ro_muxAluRo");
            sc_trace(trace, risc.muxWMT_w_terminal, "muxWMT_w_terminal");
            sc_trace(trace, risc.muxCuAddr_addr_terminal, "muxCuAddr_addr_terminal");
            // TODO: add more of: sc_trace(trace, risc. , "");
        }

        int clock_cycles = cycles;
        sc_start(clock_cycles, SC_NS);

        if (tracefile != nullptr) {
            sc_close_vcd_trace_file(trace);
        }
    
    // implement analise in tiny RISC then read the results
    
    uint32_t run_cycles = risc.get_cycle_counter(); // risc.cycles
    uint32_t outs = risc.get_end_counter(); // risc.outs

    // mallocate mamory for output
    std::vector<char> terminal_output = risc.get_output();
    size_t output_size = terminal_output.size();
    char* output = nullptr;
    if (output_size > 0) {
        output = (char *)malloc(output_size * sizeof(char));
        std::memcpy(output, terminal_output.data(), output_size);
    }
    
    struct Result result = {run_cycles, output, outs};
    return result;
}

int sc_main(int argc, char *argv[])
{

    // change if u want to test tiny risc on its own

    // tests terminal isolated:
    /*
    sc_clock clk("clk", 10, SC_NS);
    sc_signal<uint32_t> addr;
    sc_signal<uint32_t> wdata;
    sc_signal<bool> w;
    sc_signal<bool> ready;
    sc_signal<bool> end;

    TERMINAL terminal("terminal", 1, 3);
    terminal.clk(clk);
    terminal.addr(addr);
    terminal.wdata(wdata);
    terminal.w(w);
    terminal.ready(ready);
    terminal.end(end);

    sc_start(1, SC_NS);

    addr.write(0xFFFFFFFF);
    wdata.write('A');
    w.write(true);
    sc_start(20, SC_NS);
    wdata.write(0);
    w.write(true);
    sc_start(20, SC_NS);

    cout << "\n Simulation beendet" << endl;
    return 0;
    */

    // test tinyRISC:

    std::map<uint32_t, uint32_t> memory = {{0x00, 0x12345678}};
    sc_clock clk("clk", 10, SC_NS);
    sc_signal<bool> reset;

    TINY_RISC risc("risc", memory, 10, 1, 3);

    risc.reset(reset);

    sc_start(500, SC_NS);

    std::vector<char> output = risc.get_output();
    std::cout << "Terminal output: \n";
    for (char c : output)
    {
        std::cout << c;
    }
    std::cout << std::endl;

    return 0;
}