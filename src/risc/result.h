#ifndef RESULT_HPP
#define RESULT_HPP

#include <stdint.h>

struct Result {
    uint32_t cycles;
    char* output;
    uint32_t outs;
};

#ifdef __cplusplus
extern "C" {
#endif
    struct Result run_simulation(
        uint32_t cycles, 
        const char* tracefile,
        uint32_t* instructions,
        char terminalToStdout,
        uint32_t latency
    );
#ifdef __cplusplus
}
#endif

#endif