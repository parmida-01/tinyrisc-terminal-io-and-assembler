#include "cu.hpp"
#include <systemc>
#include <systemc.h>
#include <string.h>
#include <sys/stat.h>

using namespace sc_core;

int sc_main(int argc, char* argv[] ) {

    char* file = "test/tracefile_cu";
    sc_trace_file* trace = sc_create_vcd_trace_file(file);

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