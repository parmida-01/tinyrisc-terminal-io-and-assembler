#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include "assembler.h"
#include <stdio.h>

void remove_comments(char* code) {
    char* next_comment = NULL;
    while ((code != NULL) && (next_comment = strchr(code, '#'))) {
        *next_comment = ' ';
        // Move to the next line
        char* next_newline = strchr(next_comment, '\n');
        while (next_comment != next_newline) {
            if (*next_comment == '\0') {
                break;
            }
            *next_comment = ' ';
            next_comment++;
        }
        code = next_newline;
    }
}

char parse_register(char* reg, size_t* result) {
    if (reg[0] != 'x') {
        return 0;
    }
    char d1 = reg[1];
    char d2 = reg[2];
    if (d2 != '\0' && reg[3] != '\0') {
        return 0;
    }
    if (d1 < '0' || d1 > '9') {
        return 0;
    }
    if (d1 == '0' && d2 != '\0') {
        return 0;
    }
    if (d2 != '\0' && (d2 < '0' || d2 > '9')) {
        return 0;
    }
    *result = d2 != '\0' ? (d1 - '0') * 10 + (d2 - '0') : (d1 - '0');
    if (*result > 31) {
        return 0;
    }
    return 1;
}

char parse_immediate(char* imm, size_t* result, int bits) {
    if (imm[0] == '\0') {
        return 0;
    }
    char* endptr = NULL;
    errno = 0;
    if (imm[0] == '0' && imm[1] == 'x') {
        *result = strtol(imm + 2, &endptr, 16);
    }
    else if (imm[0] == '0' && imm[1] == 'b') {
        *result = strtol(imm + 2, &endptr, 2);
    }
    else {
        *result = strtol(imm, &endptr, 10);
    }
    if(*endptr != '\0' || errno == ERANGE) {
        return 0;
    }
    if(*result >= (1 << bits)) {
        return 0;
    }
    return 1;
}

size_t pack(size_t rs2, size_t rs1, size_t funct, size_t rd, size_t opcode) {
    size_t result = opcode;
    result |= rd << 7;
    result |= funct << 12;
    result |= rs1 << 15;
    result |= rs2 << 20;
    return result;
}

char parse_single_instruction(char* name, char* o1, char* o2, char* o3, size_t* result) {
    if(strcmp(name, "ld") == 0) {
        size_t reg_index = 0;
        size_t reg_out = 0;
        if(!parse_register(o1, &reg_out) || !parse_register(o2, &reg_index)) {
            return 0;
        }
        *result = pack(0, reg_index, 0, reg_out, 0b0100011);
    }
    else if(strcmp(name, "li") == 0) {
        size_t immediate = 0;
        size_t reg_out = 0;
        if(!parse_register(o1, &reg_out) || !parse_immediate(o2, &immediate, 20)) {
            return 0;
        }
        *result = pack((immediate & 0b1111100000000) >> 8, (immediate & 0b11111000) >> 3, immediate & 0b111, reg_out, 0b0100010);
        *result |= (immediate & 0b11111110000000000000) >> 13 << 25;
    }
    else if(strcmp(name, "sd") == 0) {
        size_t reg_index = 0;
        size_t reg_in = 0;
        if(!parse_register(o1, &reg_in) || !parse_register(o2, &reg_index)) {
            return 0;
        }
        *result = pack(reg_in, reg_index, 1, 0, 0b0100011);
    }
    else if(strcmp(name, "not") == 0) {
        size_t reg_in = 0;
        size_t reg_out = 0;
        if(!parse_register(o1, &reg_out) || !parse_register(o2, &reg_in)) {
            return 0;
        }
        *result = pack(0, reg_in, 0, reg_out, 0b0110011);
    }
    else if(strcmp(name, "and") == 0) {
        size_t reg_in1 = 0;
        size_t reg_in2 = 0;
        size_t reg_out = 0;
        if(!parse_register(o1, &reg_out) || !parse_register(o2, &reg_in1) || !parse_register(o3, &reg_in2)) {
            return 0;
        }
        *result = pack(reg_in2, reg_in1, 1, reg_out, 0b0110011);
    }
    else if(strcmp(name, "or") == 0) {
        size_t reg_in1 = 0;
        size_t reg_in2 = 0;
        size_t reg_out = 0;
        if(!parse_register(o1, &reg_out) || !parse_register(o2, &reg_in1) || !parse_register(o3, &reg_in2)) {
            return 0;
        }
        *result = pack(reg_in2, reg_in1, 2, reg_out, 0b0110011);
    }
    else if(strcmp(name, "add") == 0) {
        size_t reg_in1 = 0;
        size_t reg_in2 = 0;
        size_t reg_out = 0;
        if(!parse_register(o1, &reg_out) || !parse_register(o2, &reg_in1) || !parse_register(o3, &reg_in2)) {
            return 0;
        }
        *result = pack(reg_in2, reg_in1, 4, reg_out, 0b0110011);
    }
    else if(strcmp(name, "sub") == 0) {
        size_t reg_in1 = 0;
        size_t reg_in2 = 0;
        size_t reg_out = 0;
        if(!parse_register(o1, &reg_out) || !parse_register(o2, &reg_in1) || !parse_register(o3, &reg_in2)) {
            return 0;
        }
        *result = pack(reg_in2, reg_in1, 5, reg_out, 0b0110011);
    }
    else if(strcmp(name, "inc") == 0) {
        size_t reg_in = 0;
        size_t reg_out = 0;
        if(!parse_register(o1, &reg_out) || !parse_register(o2, &reg_in)) {
            return 0;
        }
        *result = pack(0, reg_in, 6, reg_out, 0b0110011);
    }
    else if(strcmp(name, "j") == 0) {
        size_t reg_in = 0;
        if(!parse_register(o1, &reg_in)) {
            return 0;
        }
        *result = pack(0, 0, 0, reg_in, 0b1100011);
    }
    else if(strcmp(name, "beq") == 0) {
        size_t reg_a = 0;
        size_t reg_b = 0;
        size_t imm = 0;
        if(!parse_register(o1, &reg_a)) {
            return 0;
        }
        if(!parse_register(o2, &reg_b)) {
            return 0;
        }
        if(!parse_immediate(o3, &imm, 12)) {
            return 0;
        }
        *result = pack(reg_b, reg_a, 1, imm & 0b11111, 0b1100011);
        *result |= (imm & 0b111111100000) << 20;
    }
    else if(strcmp(name, "bne") == 0) {
        size_t reg_a = 0;
        size_t reg_b = 0;
        size_t imm = 0;
        if(!parse_register(o1, &reg_a)) {
            return 0;
        }
        if(!parse_register(o2, &reg_b)) {
            return 0;
        }
        if(!parse_immediate(o3, &imm, 12)) {
            return 0;
        }
        *result = pack(reg_b, reg_a, 2, imm & 0b11111, 0b1100011);
        *result |= (imm & 0b111111100000) << 20;
    }
    else if(strcmp(name, "blt") == 0) {
        size_t reg_a = 0;
        size_t reg_b = 0;
        size_t imm = 0;
        if(!parse_register(o1, &reg_a)) {
            return 0;
        }
        if(!parse_register(o2, &reg_b)) {
            return 0;
        }
        if(!parse_immediate(o3, &imm, 12)) {
            return 0;
        }
        *result = pack(reg_b, reg_a, 3, imm & 0b11111, 0b1100011);
        *result |= (imm & 0b111111100000) << 20;
    }
    else if(strcmp(name, "bgt") == 0) {
        size_t reg_a = 0;
        size_t reg_b = 0;
        size_t imm = 0;
        if(!parse_register(o1, &reg_a)) {
            return 0;
        }
        if(!parse_register(o2, &reg_b)) {
            return 0;
        }
        if(!parse_immediate(o3, &imm, 12)) {
            return 0;
        }
        *result = pack(reg_b, reg_a, 4, imm & 0b11111, 0b1100011);
        *result |= (imm & 0b111111100000) << 20;
    }
    else {
        return 0;
    }
    return 1;
}

size_t assemble(const char* input, instruction_t* output) {
    size_t count = 0;
    char* code = (char*)malloc(strlen(input) + 1);
    if (code == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        return 0;
    }
    strcpy(code, input);
    remove_comments(code);

    char* last_new_line = code;
    while (1) {
        while (*last_new_line == ' ' || *last_new_line == '\t' || *last_new_line == '\n') {
            last_new_line++;
        }
        if (*last_new_line == '\0') {
            break;
        }
        char* next_newline = strchr(last_new_line, '\n');
        if(next_newline == NULL) {
            next_newline = strchr(last_new_line, '\0');
        }
        char* name_buffer = (char*)malloc(next_newline - last_new_line + 1);
        char* o1_buffer = (char*)malloc(next_newline - last_new_line + 1);
        char* o2_buffer = (char*)malloc(next_newline - last_new_line + 1);
        char* o3_buffer = (char*)malloc(next_newline - last_new_line + 1);
        if (name_buffer == NULL || o1_buffer == NULL || o2_buffer == NULL || o3_buffer == NULL) {
            free(name_buffer);
            free(o1_buffer);
            free(o2_buffer);
            free(o3_buffer);
            free(code);
            fprintf(stderr, "Memory allocation failed\n");
            return 0;
        }
        name_buffer[0] = '\0';
        o1_buffer[0] = '\0';
        o2_buffer[0] = '\0';
        o3_buffer[0] = '\0';
        char* buffers[] = {name_buffer, o1_buffer, o2_buffer, o3_buffer};

        for (int i = 0; i < 4; i++) {
            char found_comma = 0;
            while (*last_new_line != ' ' && *last_new_line != '\n' && *last_new_line != '\t' && *last_new_line != '\0' && *last_new_line != ',') {
                *buffers[i] = *last_new_line;
                buffers[i]++;
                last_new_line++;
            }
            found_comma = *last_new_line == ',';
            *buffers[i] = '\0';
            while (*last_new_line == ',' || *last_new_line == ' ' || *last_new_line == '\t') {
                if (*last_new_line == ',') {
                    found_comma = 1;
                }
                last_new_line++;
            }
            if (*last_new_line == '\0' || *last_new_line == '\n') {
                break;
            }
            if (i != 0 && !found_comma) {
                free(name_buffer);
                free(o1_buffer);
                free(o2_buffer);
                free(o3_buffer);
                free(code);
                fprintf(stderr, "Missing comma\n");
                return 0;
            }
        }

        size_t instruction;
        if(!parse_single_instruction(name_buffer, o1_buffer, o2_buffer, o3_buffer, &instruction)) {
            free(name_buffer);
            free(o1_buffer);
            free(o2_buffer);
            free(o3_buffer);
            free(code);
            fprintf(stderr, "Invalid instruction format\n");
            return 0;
        }
        if(output != NULL) {
            output[count] = instruction;
        }
        count++;
        free(name_buffer);
        free(o1_buffer);
        free(o2_buffer);
        free(o3_buffer);

        while (last_new_line < next_newline) {
            if (*last_new_line != '\n' && *last_new_line != '\0') {
                free(code);
                return 0;
            }
            last_new_line++;
        }

        if (*next_newline == '\0') {
            break;
        }

        last_new_line = next_newline + 1;
        
    }

    free(code);
    return count;
}