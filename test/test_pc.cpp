#include "pc.hpp"
#include <systemc>
#include <systemc.h>

using namespace sc_core;

int sc_main(int argc, char *argv[])
{

    sc_trace_file *trace = sc_create_vcd_trace_file("test/tracefile_pc");

    sc_clock clk("clk", 10, SC_NS);
    sc_signal<bool> enable;
    sc_signal<sc_bv<2>> j;
    sc_signal<uint32_t> next_addr;
    sc_signal<sc_bv<12>> offset;
    sc_signal<uint32_t> pc_out;

    PC pc("pc");
    pc.clk(clk);
    pc.enable(enable);
    pc.j(j);
    pc.next(next_addr);
    pc.offset(offset);
    pc.pc(pc_out);

    sc_trace(trace, clk, "clk");
    sc_trace(trace, enable, "enable");
    sc_trace(trace, j, "jump_type");
    sc_trace(trace, next_addr, "next_addr");
    sc_trace(trace, offset, "offset");
    sc_trace(trace, pc_out, "pc");

    enable.write(true);
    j.write(0b00);       // Sequentieller Modus (PC += 4)
    sc_start(10, SC_NS); // 1. Takt: PC = 0x1000 → 0x1004
    cout << "PC (nach 1. Takt) = 0x" << hex << pc_out.read() << endl;
    assert(pc_out.read() == 0x1004);

    // Relativer Sprung mit POSITIVEM Offset (PC += offset << 1)
    j.write(0b10);                // Relativer Sprung (Branches/JAL)
    offset.write(0b000000110000); // Offset = 0x30 (dezimal 48)
    sc_start(10, SC_NS);          // 2. Takt: PC = 0x1004 + (0x30 << 1) = 0x1004 + 0x60 = 0x1064
    cout << "PC (nach Sprung) = 0x" << hex << pc_out.read() << endl;
    assert(pc_out.read() == 0x1064);

    // Zurück zum sequentiellen Modus
    j.write(0b00);
    sc_start(10, SC_NS); // 3. Takt: PC = 0x1064 + 4 = 0x1068
    cout << "PC (nach Sequenz) = 0x" << hex << pc_out.read() << endl;
    assert(pc_out.read() == 0x1068);

    // sc_start(1000, SC_NS);

    sc_close_vcd_trace_file(trace);
    std::cout << "Done!" << std::endl;
    return 0;
}

// to execute
/*
    1. make test
    2. ./test/<name of module>.o

*/