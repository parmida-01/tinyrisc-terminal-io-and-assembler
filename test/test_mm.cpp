#include "main_memory.hpp"
#include <systemc>
#include <systemc.h>

using namespace sc_core;

int sc_main(int argc, char* argv[] ) {

    MAIN_MEMORY mm("mm");

    sc_clock    clk("clk")     ;

    sc_signal<uint32_t> addr    ;
    sc_signal<uint32_t> wdata   ;
    sc_signal<bool>     r       ;
    sc_signal<bool>     w       ;

    sc_signal<uint32_t> rdata   ;
    sc_signal<bool>     ready   ;

    mm.clk(clk);
    mm.addr(addr);
    mm.wdata(wdata);
    mm.r(r);
    mm.w(w);
    mm.rdata(rdata);
    mm.ready(ready);

    addr .write(0);
    wdata.write(0);
    r    .write(1);
    w    .write(0);
    rdata.write(0);
    ready.write(0);

    sc_trace_file* trace = sc_create_vcd_trace_file("test/tracefile_mm");

    sc_trace(trace, mm.addr , "addr ");
    sc_trace(trace, mm.wdata, "wdata");
    sc_trace(trace, mm.r    , "r    ");
    sc_trace(trace, mm.w    , "w    ");
    sc_trace(trace, mm.rdata, "rdata");
    sc_trace(trace, mm.ready, "ready");

    sc_start(1000, SC_NS);

    sc_close_vcd_trace_file(trace);
    std::cout << "Done!" << std::endl;
    return 0;
}

// to execute
/*
    1. make test
    2. ./test/<name of module>.o

*/