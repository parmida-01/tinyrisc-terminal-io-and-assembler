#include "cu.hpp"
#include <systemc>
#include <systemc.h>
#include <string.h>
#include <sys/stat.h>

using namespace sc_core;

int sc_main(int argc, char* argv[] ) {

    char* file = "test/tracefile_cu";
    sc_trace_file* trace = sc_create_vcd_trace_file(file);

    CU cu("cu");
    
    // signals
    sc_clock clk("clk", 1, SC_NS);
    sc_signal<uint32_t>     pcin    ;
    sc_signal<uint32_t>     datain  ;
    sc_signal<bool>         memready;
    sc_signal<uint32_t>     ro      ;
    sc_signal<bool>         overflow;

    sc_signal<bool>         pcenable;
    sc_signal<sc_bv<2>>     pcj     ;
    sc_signal<sc_bv<12>>    pcoffset;
    sc_signal<uint32_t>     addr    ;
    sc_signal<bool>         rmem    ;
    sc_signal<bool>         wmem    ;
    sc_signal<sc_bv<3>>     op      ;
    sc_signal<sc_bv<5>>     a1      ;
    sc_signal<sc_bv<5>>     a2      ;
    sc_signal<sc_bv<5>>     a3      ;
    sc_signal<bool>         we      ;
    sc_signal<uint8_t>      rsource ;
    sc_signal<uint8_t>      msource ;
    sc_signal<uint8_t>      select  ;    
    sc_signal<uint8_t>     selectReg; 

    cu.pcin(pcin);
    cu.datain(datain);
    cu.memready(memready);
    cu.ro(ro);
    cu.overflow(overflow);
    cu.pcenable(pcenable);
    cu.pcj(pcj);
    cu.pcoffset(pcoffset);
    cu.addr(addr);
    cu.rmem(rmem);
    cu.wmem(wmem);
    cu.op(op);
    cu.a1(a1);
    cu.a2(a2);
    cu.a3(a3);
    cu.we(we);
    cu.rsource(rsource);
    cu.msource(msource);
    cu.select(select);
    cu.selectReg(selectReg);

    cu.clk(clk);

    pcin    .write(0);
    datain  .write(0);
    memready.write(1);
    ro      .write(0);
    overflow.write(0);
    pcenable.write(1);
    pcj     .write(0);
    pcoffset.write(0);
    addr    .write(0);
    rmem    .write(0);
    wmem    .write(0);
    op      .write(0);
    a1      .write(0);
    a2      .write(0);
    a3      .write(0);
    we      .write(0);
    rsource .write(0);
    msource .write(0);
    select  .write(0);
    selectReg.write(0);

    sc_trace(trace, cu.selectReg,"selectReg");
    sc_trace(trace, cu.pcin    , "pcin    ");
    sc_trace(trace, cu.datain  , "datain  ");
    sc_trace(trace, cu.memready, "memready");
    sc_trace(trace, cu.ro      , "ro      ");
    sc_trace(trace, cu.overflow, "overflow");
    sc_trace(trace, cu.pcenable, "pcenable");
    sc_trace(trace, cu.pcj     , "pcj     ");
    sc_trace(trace, cu.pcoffset, "pcoffset");
    sc_trace(trace, cu.addr    , "addr    ");
    sc_trace(trace, cu.rmem    , "rmem    ");
    sc_trace(trace, cu.wmem    , "wmem    ");
    sc_trace(trace, cu.op      , "op      ");
    sc_trace(trace, cu.a1      , "a1      ");
    sc_trace(trace, cu.a2      , "a2      ");
    sc_trace(trace, cu.a3      , "a3      ");
    sc_trace(trace, cu.we      , "we      ");
    sc_trace(trace, cu.rsource , "rsource ");
    sc_trace(trace, cu.msource , "msource ");
    sc_trace(trace, cu.select  , "select  ");

    sc_start(100, SC_NS);

    sc_close_vcd_trace_file(trace);
    std::cout << "Done!" << std::endl;
    return 0;
}

// to execute
/*
    1. make test
    2. ./test/<name of module>.o

*/