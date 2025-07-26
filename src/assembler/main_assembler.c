#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <getopt.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "assembler.h"

int parse_cli(int argc, char** argv, char** input_file, char** output_file, char*** libs, int* libs_count) {
    static struct option long_options[] = {
        {"output", required_argument, 0, 'o'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };

    int opt;

    while ((opt = getopt_long(argc, argv, "ho:", long_options, NULL)) != -1) {
        switch (opt) {
            case 'h':
                printf("Usage: %s [options] <input_file> [library1] [library2] ...\n", argv[0]);
                printf("Options:\n");
                printf("  -o, --output <file>   Specify output file, default 'a.out'\n");
                printf("  -h, --help            Show this help message\n");
                printf("  [library1] ...        Specify any additional .S assembler libraries\n");
                return 0;
            case 'o':
                *output_file = optarg;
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

    // set input files
    *input_file = argv[optind];
    optind++;

    // save paths to linked libraries in an array
    if (optind < argc) {
        *libs_count = argc - optind;
        *libs = malloc(*libs_count * sizeof(char*));
        if (*libs == NULL) {
            fprintf(stderr, "Failed to allocate memory for liblaries log.\n");  
            return 1;
        }
        int i = 0;
        while (optind < argc) {
            (*libs)[i] = argv[optind];
            optind++;
            i++;
        }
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

char validate_write(const char *path) {
    FILE* file;
    if (!(file = fopen(path, "w"))) {
        return 0;
    }
    fclose(file);
    return 1;
}

void to_binary(uint32_t num, char* str) {
    for (int i = 31; i >= 0; i--) {
        str[i] = (num & 1) ? '1' : '0';
        num >>= 1;
    }
    str[32] = '\0';
}

char read_libraries(char *path, char** input, size_t *input_size) {
    // check if library file has valid format *.S
    char* file_type = path;
    int i = 0;
    while (*(path + i) != '\0') {
        if(*(path + i) == '.') {
            file_type = path + i;
        }
        i++;
    }
    if (*(path + i) != '\0') {
        fprintf(stderr, "Error by validating library %s\n", path);
        return 1;
    }
    if (strcmp(file_type, ".S")) {
        fprintf(stderr, "Invalid file type of library %s. Assembler library has to be of .S type.\n", path);
        return 1;
    }

    FILE* file = validate_and_open_read(path);
    if (file == NULL) {
        fprintf(stderr, "Failed to open input file '%s'.\n", path);
        return 1;
    }
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    // reallocate memory 
    char *new_input = realloc(*input, *input_size + file_size + 2);
    if (new_input == NULL) {
        fprintf(stderr, "Failed to realloc input buffer.\n");
        fclose(file);
        return 1;
    }
    *input = new_input;

    (*input)[*input_size] = '\n';
    size_t read_bytes = fread(*input + *input_size + 1, 1, file_size, file);
    fclose(file);

    *input_size += read_bytes + 1;

    return 0;
}

char write_ebreak(char** input, size_t *input_size) {
    const char* ebreak_str = "ebreak";
    size_t ebreak_size = strlen(ebreak_str);

    char *new_input = realloc(*input, *input_size + ebreak_size + 2);
    if (new_input == NULL) {
        fprintf(stderr, "Failed to realloc input buffer for ebreak statement.\n");
        return 1;
    }
    *input = new_input;
    (*input)[*input_size] = '\n';
    memcpy(*input + *input_size + 1, ebreak_str, ebreak_size);
    *input_size += ebreak_size + 1;
    return 0;
}

int main(int argc, char** argv) {

    char* output_file = "a.out"; // Default output file name
    char* input_file = NULL;
    char** libs = NULL;
    int libs_count = 0;

    int result = parse_cli(argc, argv, &input_file, &output_file, &libs, &libs_count);
    if (result != 0 || input_file == NULL) {
        return result;
    }

    if (!validate_write(output_file)) {
        fprintf(stderr, "Output file '%s' was not accessible.\n", output_file);
        free(libs);
        return 1;
    }

    FILE* file = validate_and_open_read(input_file);
    if (file == NULL) {
        fprintf(stderr, "Failed to open input file '%s'.\n", input_file);
        free(libs);
        return 1;
    }
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    char* input = (char*)malloc(file_size + 1);
    if (input == NULL) {
        fprintf(stderr, "Failed to allocate memory for input file.\n");
        fclose(file);
        free(libs);
        return 1;
    }
    fread(input, 1, file_size, file);
    fclose(file);

    
    size_t input_size = file_size;
    // write the ebreak statement between program and libraries
    if (write_ebreak(&input, &input_size)) {
        free(input);
        free(libs);
        return 1;
    }
    // read libraries to input buffer
    for (size_t i = 0; i < libs_count; i++) {
        char* ptr = input + file_size + 1;
        if (read_libraries(libs[i], &input, &input_size)) {
            free(input);
            free(libs);
            return 1;
        }
    }

    input[input_size] = '\0'; // Null-terminate the string
    free(libs);
    
    size_t output_size = assemble(input, NULL);
    if (output_size == 0) {
        fprintf(stderr, "Failed to assemble the input.\n");
        free(input);
        return 1;
    }

    instruction_t* output = (instruction_t*)malloc(output_size * sizeof(instruction_t));
    assemble(input, output);

    file = fopen(output_file, "w");
    if (file == NULL) {
        fprintf(stderr, "Failed to open output file '%s'.\n", output_file);
        free(input);
        free(output);
        return 1;
    }
    char binary_buffer[33];
    for (size_t i = 0; i < output_size; i++) {
        to_binary(output[i], binary_buffer);
        fprintf(file, "%s\n", binary_buffer);
    }
    fclose(file);
    free(input);
    free(output);
    return 0;
}