#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

extern struct Result run_simulation(
    uint32_t cycles, 
    const char* tracefile,
    uint32_t* instructions,
    char terminalToStdout,
    uint32_t latency
);

int main(int argc, char* argv[]) {
    return 0;
}