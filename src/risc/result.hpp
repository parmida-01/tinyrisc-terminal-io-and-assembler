#ifndef RESULT_HPP
#define RESULT_HPP

struct Result {
    uint32_t cycles;
    char* output;
    uint32_t outs;

    Result(uint32_t c, char* oput, uint32_t os) {
        cycles = c;
        output = oput;
        outs = os;
    }
};

extern "C" struct Result run_simulation(uint32_t cycles, const char* tracefile, uint32_t* instructions, char terminalToStdout, uint32_t latency);

#endif