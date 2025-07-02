#include <systemc>
#include "systemc.h"
#include "result.hpp"
#include "tinyRISC.hpp"
#include "tracefile.hpp"
#include "terminal.hpp" //um terminal zu testen
#include <iostream>     //um terminal zu testen
#include <map>
using namespace sc_core;
using namespace std; // um terminal zu testen

// helpers
void loadInstructions(std::map<uint32_t, uint32_t> initialMemory, uint32_t *instructions)
{
    int instrLength = sizeof(instructions) / sizeof(instructions[0]);
    uint32_t startAddress = 0x1000;
    for (int a = 0; a < instrLength; a++)
    {
        initialMemory[startAddress + (a * 4)] = instructions[a];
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

    // TODO: when terminal modul and its integration is ready find a way to
    // set latency and terminalTOStdout
    // initialize tinyRISC
    uint32_t period = 1;
    TINY_RISC risc("risc", initialMemory, period);
    sc_signal<bool> reset;
    risc.reset(reset);
    reset.write(false);

    // initialize tracefile when one exists ???

    sc_start((int)cycles, SC_NS);

    // implement analise in tiny RISC then read the results
    // int cycles = tinyRisc.cycles
    // char* output = tinyRISC.output
    // int outs = tinyRISC.outs
    Result result(0, nullptr, 0);
    return result;
}

int sc_main(int argc, char *argv[])
{
    // std::cout << "ERROR" << std::endl;
    //  change if u want to test tiny risc on its own
    sc_clock clk("clk", 10, SC_NS);
    sc_signal<uint32_t> addr;
    sc_signal<uint32_t> wdata;
    sc_signal<bool> w;
    sc_signal<bool> ready;
    sc_signal<bool> end;

    TERMINAL *terminal("terminal");
    terminal->configure(false, 10);
    terminal.clk(clk);
    terminal.addr(addr);
    terminal.wdata(wdata);
    terminal.w(w);
    terminal.ready(ready);
    terminal.end(end);

    addr.write(0);
    wdata.write(0);
    w.write(false);

    sc_start(10, SC_NS);

    addr.write(0xFFFFFFFF);
    wdata.write('H');
    w.write(true);
    sc_start(10, SC_NS);
    w.write(false);

    wdata.write(0);
    w.write(true);

    sc_start(10, SC_NS);

    w.write(false);

    sc_start(50, SC_NS);

    cout << "\n Simulation beendet" << endl;
    return 0;
}