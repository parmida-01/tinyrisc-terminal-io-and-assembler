#include "terminal.hpp"
#include <systemc>
#include <systemc.h>

using namespace sc_core;

int sc_main(int argc, char* argv[] ) {

    sc_trace_file* trace = sc_create_vcd_trace_file("test/tracefile_terminal");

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