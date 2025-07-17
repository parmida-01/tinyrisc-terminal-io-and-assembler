#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdint.h>
#include <getopt.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include "result.h"

extern struct Result run_simulation(
    uint32_t cycles,
    const char *tracefile,
    uint32_t *instructions,
    char terminalToStdout,
    uint32_t latency);

// convert a null terminated string to a uint32_t
int convert_uint32_t(char* c, uint32_t* cycles) {
    errno = 0;
    char* endptr;

    *cycles = (uint32_t)strtoul(c, &endptr, 10);

    if (endptr == c || *endptr != '\0') {
        fprintf(stderr, "Invalid argument: %s could not be converted to uint32_t\n", c);
        return 1;
    } else if (errno == ERANGE) {
        fprintf(stderr, "Invalid argument: %s over- or underflows uint32_t\n", c);
        return 1;
    }
    return 0;
}

/*
* overall structure of functions parse_cli(...), validate_and_open_read(...) and validate_write(...)
* is based on solution to a homework exercise P4-Mini-Projekt Assemblierer
*/

char validate_write(const char *path) {
    FILE* file;
    if (!(file = fopen(path, "w"))) {
        return 0;
    }
    fclose(file);
    return 1;
}

char validate_tracefile(char *path) {
    //TODO: finish 
    char* file_type = path;
    int i = 0;
    while (*(path + i) != '\0') {
        if(*(path + i) == '.') {
            file_type = path + i;
        }
        i++;
    }
    if (*(path + i) != '\0') {
        fprintf(stderr, "Error by validating tracefile %s\n", path);
        return 0;
    }
    if (strcmp(file_type, ".vcd")) {
        fprintf(stderr, "Invalid file type of tracefile %s. Tracefile has to be of type .vcd.\n", path);
        return 0;
    }
    *(file_type) = '\0';
    return 1;
}

// commend line parsing
int parse_cli(int argc, char** argv, char** input_file, char** terminal_file, char** trace_file, uint32_t* cycles, uint32_t* latency) {
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"cycles", required_argument, 0, 'c'},
        {"tf", required_argument, 0, 'f'},
        {"terminal-file", required_argument, 0, 't'},
        {"latency", required_argument, 0, 'l'},
        {0, 0, 0, 0}
    };

    int opt;
    int option_index = 0;

    while ((opt = getopt_long(argc, argv, "hc:f:t:l:", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'h':
                printf("Usage: %s [options] <input_file>\n", argv[0]);
                printf("Options:\n");
                printf("  -h, --help                Show this help message\n");
                printf("  --cycles <uint32_t>       Specify number of cycles that are supposed to be simulated\n");
                printf("  --terminal-file <file>    Specify termianl file, by default will be writen to local terminal\n");
                printf("  --latency <uint32_t>      Specify the number of cycles needed for writing one walue to terminal\n");
                printf("  --tf <file>               Specify tracefile");
                printf("\n");
                return 0;
            case 'c':
                if (convert_uint32_t(optarg, cycles) != 0) {
                        return 1;
                    }
                    break;
            case 'l':
                if (convert_uint32_t(optarg, latency) != 0) {
                    return 1;
                }
                break;
            case 'f':
                if (!validate_write(optarg)) {
                    fprintf(stderr, "Invalid argument: %s is not a valid file\n", optarg);
                    return 1;
                }
                *trace_file = optarg;
                if (!validate_tracefile(*trace_file)) {
                    return 1;
                }
                break;
            case 't':
                if (!validate_write(optarg)) {
                    fprintf(stderr, "Invalid argument: %s is not a valid file\n", optarg);
                    return 1;
                }
                *terminal_file = optarg;
                break;
            case '?':
                // Unknown option
                fprintf(stderr, "Unknown option: -%c\n", optopt);
                return 1;
            default:
                // This should not happen
                fprintf(stderr, "Unexpected error while parsing options.\n");
                return 1;
        }
    }

    if (optind >= argc) {
        fprintf(stderr, "No input file specified.\n");
        return 1;
    }

    while (optind < argc) {
        if (*input_file != NULL) {
            fprintf(stderr, "Too many input files specified.\n");
            return 1;
        }
        *input_file = argv[optind];
        optind++;
    }

    return 0;
}

FILE* validate_and_open_read(const char *path) {
    FILE* file;
    if (!(file = fopen(path, "r"))) {
        return NULL;
    }

    struct stat statbuf;
    if (fstat(fileno(file), &statbuf)) {
        fclose(file);
        return NULL;
    }
    if (!S_ISREG(statbuf.st_mode) || statbuf.st_size <= 0) {
        fclose(file);
        return NULL;
    }
    return file;
}


int main(int argc, char* argv[]) {

    char* input_file = NULL;
    char* terminal_file = NULL;
    char* trace_file = NULL;
    uint32_t cycles = 10000;
    uint32_t latency = 100;
    char terminalToStdout = 1;

    // command line parsing
    int result = parse_cli(argc, argv, &input_file, &terminal_file, &trace_file, &cycles, &latency);
    if (result != 0 || input_file == NULL) {
        printf("Error: invalid result after parsing\n");
        return result;
    }

    // when terminal file was given setting terminalToStdout to 0
    if (terminal_file != NULL) {
        terminalToStdout = 0;
    }

    // read input file to buffer
    FILE* file = validate_and_open_read(input_file);
    if (file == NULL) {
        fprintf(stderr, "Failed to open the input file %s\n", input_file);
        return 1;
    }
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    char* input = (char*)malloc(file_size + 1);
    if (input == NULL) {
        fprintf(stderr, "Failed to allocate memory for input file.\n");
        fclose(file);
        return 1;
    }
    fread(input, 1, file_size, file);
    fclose(file);
    input[file_size] = '\0'; // Null-terminate the string

    // convert buffer to uint32_t* instructions
    // first element of instructions array saves number of saved uint32_t numbers
    size_t instr_size = (file_size/33);
    uint32_t* instructions = (uint32_t*)malloc((instr_size + 1)*sizeof(uint32_t));
    if (instructions == NULL) {
        fprintf(stderr, "Failed to allocate memory for instructions.\n");
        return 1;
    }

    char* ptr = input;
    int index = 1;
    // index 0 of the array instructions contains length of this array
    instructions[0] = instr_size;
    while (*ptr != '\0') {
        uint32_t instr = 0;
        for (int i = 0; i < 32; i++) {
            if (ptr[0] == '1') {
                instr = (instr << 1) + 1;
            } else if (ptr[0] == '0') {
                instr = (instr << 1);
            } else {
                fprintf(stderr, "Invalid input code. Could not read the binary.\n");
                free(instructions);
                return 1;
            }
            ptr++;
        }
        instructions[index] = instr;
        index++;
        ptr++;
    }

    free(input);
    // run simulation 
    struct Result simulation_result = run_simulation(cycles, trace_file, instructions, terminalToStdout, latency);

    free(instructions);
    // write output from results in a terminal file
    if ( terminalToStdout == 0 && simulation_result.output != NULL) {
        file = fopen(terminal_file, "w");
        if (file == NULL) {
            fprintf(stderr, "Failed to open terminal file '%s'.\n", terminal_file);
            free(simulation_result.output);
            return 1;
        }
        // write output from char* to file
        char* output = simulation_result.output;
        uint32_t outs = simulation_result.outs;
        for (uint32_t i = 0; i < outs; i++) {
            fprintf(file, "%s\n", output);
            output += strlen(output) + 1;
        }
        fclose(file);
        free(simulation_result.output);
    }

    printf("Number of outputs to terminal: %d\n", simulation_result.outs);
    printf("Number of cycles needed to run this program: %d\n", simulation_result.cycles);
    
    return 0;
}