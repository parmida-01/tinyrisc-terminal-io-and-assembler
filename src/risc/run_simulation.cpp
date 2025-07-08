#include <systemc>
#include "systemc.h"
#include "result.h"
#include <cstring>
#include "tinyRISC.hpp"
// #include "tracefile.hpp"
#include "terminal.hpp" //um terminal zu testen
#include <iostream>     //um terminal zu testen
#include <map>
using namespace sc_core;
using namespace std; // um terminal zu testen

// helpers
void loadInstructions(std::map<uint32_t, uint32_t> initialMemory, uint32_t *instructions)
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

    // TODO: run simulation
    /*
        // TODO: when terminal modul and its integration is ready find a way to set latency and terminalTOStdout
        // initialize tinyRISC
        uint32_t period = 1;
        TINY_RISC risc("risc", initialMemory, period);
        sc_signal<bool> reset;
        risc.reset(reset);
        reset.write(false);

        // TODO: initialize tracefile when one exists

        sc_start((int)cycles, SC_NS);
    */
    // implement analise in tiny RISC then read the results
    // mallocate mamory for output
    // int cycles = tinyRisc.cycles
    // char* output = tinyRISC.output
    // int outs = tinyRISC.outs
    char *output = (char *)malloc(10 * sizeof(char));
    char tmp[10] = {'y', 'a', 'h', '\0', 'e', 'l', 'o', 'n', 'o', '\0'};
    std::memcpy(output, tmp, 10);
    struct Result result = {0, nullptr, 2};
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