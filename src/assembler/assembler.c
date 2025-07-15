#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include "assembler.h"
#include <stdio.h>
#include <stdbool.h>
#include <ctype.h>

/*
The following implementation builds upon the example solution from "P4-Mini-Projekt Assemblierer"

It uses a two pass assembler approach:
    1. In the first pass, all labels are identified and stored in a symbol table
    along with their corresponding instruction position (offset).
    Labels are removed after recording.

    2. In the second pass, the actual machine code is generated.
    For jump instructions (e.g., 'jal'), label references are resolved to
    byte offsets using the symbole table entries.

The assembler supports both immediate offsets and label targets for jumps.
Backward jumps are explicitly disallowed as per the project specification.
*/

// saving labels with their offset
// label_t is a user definded data type with name and position
typedef struct
{
    char *name;
    size_t position;
} label_t;

// remove comments and process label definitions.
// Label names and their corresponding instruction positions are saved
// in a dynmacially allocated label table(label_t*).
// Labels are detected by the ':' character and stripped from the code.
// Comments starting with '#' are removed as well.
int preprocess_code(char *code, label_t **labels, size_t *label_count)
{
    if (code == NULL || labels == NULL || label_count == NULL)
    {
        fprintf(stderr, "Invalid arguments to preprocess_code\n");
        return 0;
    }

    char *line = code;
    size_t current_position = 0;

    while (*line != '\0')
    {
        while (*line == ' ' || *line == '\t')
        {
            line++;
        }

        if (*line == '\n')
        {
            line++;
            continue;
        }

        char *line_end = strchr(line, '\n');
        if (line_end == NULL)
        {
            line_end = line + strlen(line);
        }

        // Check for label definition
        char *colon_pos = strchr(line, ':');
        if (colon_pos != NULL && colon_pos < line_end)
        {
            bool has_internal_whitespace = false;
            char *last_non_space = colon_pos - 1;

            while (last_non_space >= line && (*last_non_space == ' ' || *last_non_space == '\t'))
            {
                last_non_space--;
            }

            // Check if any space exists before last_non_space
            for (char *p = line; p <= last_non_space; p++)
            {
                if (*p == ' ' || *p == '\t')
                {
                    has_internal_whitespace = true;
                    fprintf(stderr, "The label has at least one internal whitespace\n");
                    return 0;
                }
            }

            bool is_valid_label = !has_internal_whitespace;
            for (char *p = line; p <= last_non_space; p++)
            {
                if (!isdigit((unsigned char)*p) && !islower((unsigned char)*p) && *p != '_')
                {
                    is_valid_label = false;
                    fprintf(stderr, "The label has invalid characters.\n");
                    return 0;
                }
            }

            // Check what comes after the label
            if (is_valid_label)
            {
                char *after_colon = colon_pos + 1;
                while (after_colon < line_end && (*after_colon == ' ' || *after_colon == '\t'))
                {
                    after_colon++;
                }

                if (after_colon < line_end && *after_colon != '#')
                {
                    is_valid_label = false;
                    return 0;
                }
            }

            if (is_valid_label)
            {
                // resize labels array
                label_t *new_labels = realloc(*labels, (*label_count + 1) * sizeof(label_t));

                if (new_labels == NULL)
                {
                    fprintf(stderr, "Memory allocation failed\n");
                    return 0;
                }
                *labels = new_labels;

                char *name_end = last_non_space + 1;

                size_t name_len = name_end - line;
                (*labels)[*label_count].name = malloc(name_len + 1);
                if ((*labels)[*label_count].name == NULL)
                {
                    fprintf(stderr, "Memory allocation failed\n");
                    return 0;
                }

                strncpy((*labels)[*label_count].name, line, name_len);
                (*labels)[*label_count].name[name_len] = '\0';

                // Store label position
                (*labels)[*label_count].position = current_position;
                (*label_count)++;

                // Erase label definition with spaces including colon
                memset(line, ' ', colon_pos - line + 1);
            }
        }

        char *comment_pos = strchr(line, '#');
        if (comment_pos != NULL && comment_pos < line_end)
        {
            memset(comment_pos, ' ', line_end - comment_pos);
        }

        bool has_instruction = false;
        for (char *p = line; p < line_end; p++)
        {
            if (*p != ' ' && *p != '\t' && *p != '#')
            {
                has_instruction = true;
                break;
            }
        }

        if (has_instruction)
        {
            current_position += 4;
        }

        line = line_end;
        if (*line == '\n')
        {
            line++;
        }
    }
    return 1;
}

// this function finds the position for a label via the look-up table
size_t find_label_position(label_t *labels, size_t label_count, const char *name)
{
    for (size_t i = 0; i < label_count; i++)
    {
        if (strcmp(labels[i].name, name) == 0)
        {
            fprintf(stderr, "find label position successfull\n");
            return labels[i].position;
        }
    }
    fprintf(stderr, "find label position failed\n");
    return (size_t)-1;
}

char parse_register(char *reg, size_t *result)
{
    if (reg[0] != 'x')
    {
        return 0;
    }
    char d1 = reg[1];
    char d2 = reg[2];
    if (d2 != '\0' && reg[3] != '\0')
    {
        return 0;
    }
    if (d1 < '0' || d1 > '9')
    {
        return 0;
    }
    if (d1 == '0' && d2 != '\0')
    {
        return 0;
    }
    if (d2 != '\0' && (d2 < '0' || d2 > '9'))
    {
        return 0;
    }
    *result = d2 != '\0' ? (d1 - '0') * 10 + (d2 - '0') : (d1 - '0');
    if (*result > 31)
    {
        return 0;
    }
    return 1;
}

// extended to calculate the offset for a label
// used in functions where a label could be addressed
char parse_immediate_or_label(char *imm, size_t *result, int bits, label_t *labels, size_t label_count, size_t current_position)
{
    if (imm == NULL || imm[0] == '\0')
    {
        fprintf(stderr, "parse failed at the beginning\n");
        return 0;
    }
    char *endptr = NULL;
    errno = 0;
    if (imm[0] == '0' && imm[1] == 'x')
    {
        *result = strtol(imm + 2, &endptr, 16);
    }
    else if (imm[0] == '0' && imm[1] == 'b')
    {
        *result = strtol(imm + 2, &endptr, 2);
    }
    else
    {
        *result = strtol(imm, &endptr, 10);
    }
    if (*endptr == '\0' && errno != ERANGE)
    { // it is an immediate
        if (*result >= (1 << bits))
        {
            return 0;
        }
        return 1;
    }

    size_t target = find_label_position(labels, label_count, imm);
    if (target == (size_t)-1 || target <= current_position)
    {
        fprintf(stderr, "Position of a label was wrong\n");

        return 0;
    }

    fprintf(stderr, "target: %zu, current: %zu\n", target, current_position);

    *result = target - current_position;

    return 1;
}

char parse_immediate(char *imm, size_t *result, int bits)
{
    if (imm[0] == '\0')
    {
        return 0;
    }
    char *endptr = NULL;
    errno = 0;
    if (imm[0] == '0' && imm[1] == 'x')
    {
        *result = strtol(imm + 2, &endptr, 16);
    }
    else if (imm[0] == '0' && imm[1] == 'b')
    {
        *result = strtol(imm + 2, &endptr, 2);
    }
    else
    {
        *result = strtol(imm, &endptr, 10);
    }
    if (*endptr != '\0' || errno == ERANGE)
    {
        return 0;
    }
    if (*result >= (1 << bits))
    {
        return 0;
    }
    return 1;
}

size_t pack(size_t rs2, size_t rs1, size_t funct, size_t rd, size_t opcode)
{
    size_t result = opcode;
    result |= rd << 7;
    result |= funct << 12;
    result |= rs1 << 15;
    result |= rs2 << 20;
    return result;
}

// supporting jal instructions and labels instead of immediates
char parse_single_instruction(char *name, char *o1, char *o2, char *o3, size_t *result, label_t *labels, size_t label_count, size_t current_position)
{
    if (strcmp(name, "ld") == 0)
    {
        size_t reg_index = 0;
        size_t reg_out = 0;
        if (!parse_register(o1, &reg_out) || !parse_register(o2, &reg_index))
        {
            return 0;
        }
        *result = pack(0, reg_index, 0, reg_out, 0b0100011);
    }
    else if (strcmp(name, "sd") == 0)
    {
        size_t reg_index = 0;
        size_t reg_in = 0;
        if (!parse_register(o1, &reg_in) || !parse_register(o2, &reg_index))
        {
            return 0;
        }
        *result = pack(reg_in, reg_index, 1, 0, 0b0100011);
    }
    else if (strcmp(name, "not") == 0)
    {
        size_t reg_in = 0;
        size_t reg_out = 0;
        if (!parse_register(o1, &reg_out) || !parse_register(o2, &reg_in))
        {
            return 0;
        }
        *result = pack(0, reg_in, 0, reg_out, 0b0110011);
    }
    else if (strcmp(name, "and") == 0)
    {
        size_t reg_in1 = 0;
        size_t reg_in2 = 0;
        size_t reg_out = 0;
        if (!parse_register(o1, &reg_out) || !parse_register(o2, &reg_in1) || !parse_register(o3, &reg_in2))
        {
            return 0;
        }
        *result = pack(reg_in2, reg_in1, 1, reg_out, 0b0110011);
    }
    else if (strcmp(name, "or") == 0)
    {
        size_t reg_in1 = 0;
        size_t reg_in2 = 0;
        size_t reg_out = 0;
        if (!parse_register(o1, &reg_out) || !parse_register(o2, &reg_in1) || !parse_register(o3, &reg_in2))
        {
            return 0;
        }
        *result = pack(reg_in2, reg_in1, 2, reg_out, 0b0110011);
    }
    else if (strcmp(name, "add") == 0)
    {
        size_t reg_in1 = 0;
        size_t reg_in2 = 0;
        size_t reg_out = 0;
        if (!parse_register(o1, &reg_out) || !parse_register(o2, &reg_in1) || !parse_register(o3, &reg_in2))
        {
            return 0;
        }
        *result = pack(reg_in2, reg_in1, 4, reg_out, 0b0110011);
    }
    else if (strcmp(name, "sub") == 0)
    {
        size_t reg_in1 = 0;
        size_t reg_in2 = 0;
        size_t reg_out = 0;
        if (!parse_register(o1, &reg_out) || !parse_register(o2, &reg_in1) || !parse_register(o3, &reg_in2))
        {
            return 0;
        }
        *result = pack(reg_in2, reg_in1, 5, reg_out, 0b0110011);
    }
    else if (strcmp(name, "inc") == 0)
    {
        size_t reg_in = 0;
        size_t reg_out = 0;
        if (!parse_register(o1, &reg_out) || !parse_register(o2, &reg_in))
        {
            return 0;
        }
        *result = pack(0, reg_in, 6, reg_out, 0b0110011);
    }
    else if (strcmp(name, "j") == 0)
    {
        size_t reg_in = 0;
        if (!parse_register(o1, &reg_in))
        {
            return 0;
        }

        *result = pack(0, 0, 0, reg_in, 0b1100011);
    }
    else if (strcmp(name, "beq") == 0)
    {
        size_t reg_a = 0;
        size_t reg_b = 0;
        size_t imm = 0;
        if (!parse_register(o1, &reg_a))
        {
            return 0;
        }
        if (!parse_register(o2, &reg_b))
        {
            return 0;
        }
        if (!parse_immediate_or_label(o3, &imm, 12, labels, label_count, current_position))
        {
            return 0;
        }
        *result = pack(reg_b, reg_a, 1, imm & 0b11111, 0b1100011);
        *result |= (imm & 0b111111100000) << 20;
    }
    else if (strcmp(name, "bne") == 0)
    {
        size_t reg_a = 0;
        size_t reg_b = 0;
        size_t imm = 0;
        if (!parse_register(o1, &reg_a))
        {
            return 0;
        }
        if (!parse_register(o2, &reg_b))
        {
            return 0;
        }
        if (!parse_immediate_or_label(o3, &imm, 12, labels, label_count, current_position))
        {
            return 0;
        }
        *result = pack(reg_b, reg_a, 2, imm & 0b11111, 0b1100011);
        *result |= (imm & 0b111111100000) << 20;
    }
    else if (strcmp(name, "blt") == 0)
    {
        size_t reg_a = 0;
        size_t reg_b = 0;
        size_t imm = 0;
        if (!parse_register(o1, &reg_a))
        {
            return 0;
        }
        if (!parse_register(o2, &reg_b))
        {
            return 0;
        }
        if (!parse_immediate_or_label(o3, &imm, 12, labels, label_count, current_position))
        {
            return 0;
        }
        *result = pack(reg_b, reg_a, 3, imm & 0b11111, 0b1100011);
        *result |= (imm & 0b111111100000) << 20;
    }
    else if (strcmp(name, "bgt") == 0)
    {
        size_t reg_a = 0;
        size_t reg_b = 0;
        size_t imm = 0;
        if (!parse_register(o1, &reg_a))
        {
            return 0;
        }
        if (!parse_register(o2, &reg_b))
        {
            return 0;
        }
        if (!parse_immediate_or_label(o3, &imm, 12, labels, label_count, current_position))
        {
            return 0;
        }
        *result = pack(reg_b, reg_a, 4, imm & 0b11111, 0b1100011);
        *result |= (imm & 0b111111100000) << 20;
    }
    else if (strcmp(name, "jal") == 0)
    { // jal function extension
        size_t rd = 0;
        size_t offset = 0;
        if (!parse_register(o1, &rd))
        {
            fprintf(stderr, "parse_register in jal failed\n");
            return 0;
        }

        if (!parse_immediate_or_label(o2, &offset, 12, labels, label_count, current_position))
        {
            fprintf(stderr, "parse_immediate_or_label in jal failed\n");
            return 0;
        }

        *result = pack(offset, 0, 0, rd, 0b1100011);
    }
    else
    {
        return 0;
    }
    return 1;
}

size_t assemble(const char *input, instruction_t *output)
{
    size_t count = 0;
    char *code = (char *)malloc(strlen(input) + 1);
    if (code == NULL)
    {
        fprintf(stderr, "Memory allocation failed\n");
        return 0;
    }
    strcpy(code, input);

    // store labels
    label_t *labels = NULL;
    size_t label_count = 0;

    if (!preprocess_code(code, &labels, &label_count))
    {
        for (size_t i = 0; i < label_count; i++)
        {
            free(labels[i].name);
        }
        free(labels);
        free(code);
        fprintf(stderr, "Processing the code failed\n");
        return 0;
    }

    char *last_new_line = code;
    size_t current_position = 0;

    while (1)
    {
        while (*last_new_line == ' ' || *last_new_line == '\t' || *last_new_line == '\n')
        {
            last_new_line++;
        }
        if (*last_new_line == '\0')
        {
            break;
        }
        char *next_newline = strchr(last_new_line, '\n');
        if (next_newline == NULL)
        {
            next_newline = strchr(last_new_line, '\0');
        }
        char *name_buffer = (char *)malloc(next_newline - last_new_line + 1);
        char *o1_buffer = (char *)malloc(next_newline - last_new_line + 1);
        char *o2_buffer = (char *)malloc(next_newline - last_new_line + 1);
        char *o3_buffer = (char *)malloc(next_newline - last_new_line + 1);
        if (name_buffer == NULL || o1_buffer == NULL || o2_buffer == NULL || o3_buffer == NULL)
        {
            free(name_buffer);
            free(o1_buffer);
            free(o2_buffer);
            free(o3_buffer);

            // free the heap section for labels
            for (size_t i = 0; i < label_count; i++)
            {
                free(labels[i].name);
            }

            free(labels);

            free(code);
            fprintf(stderr, "Memory allocation failed\n");
            return 0;
        }
        name_buffer[0] = '\0';
        o1_buffer[0] = '\0';
        o2_buffer[0] = '\0';
        o3_buffer[0] = '\0';
        char *buffers[] = {name_buffer, o1_buffer, o2_buffer, o3_buffer};

        for (int i = 0; i < 4; i++)
        {
            char found_comma = 0;
            while (*last_new_line != ' ' && *last_new_line != '\n' && *last_new_line != '\t' && *last_new_line != '\0' && *last_new_line != ',')
            {
                *buffers[i] = *last_new_line;
                buffers[i]++;
                last_new_line++;
            }
            found_comma = *last_new_line == ',';
            *buffers[i] = '\0';
            while (*last_new_line == ',' || *last_new_line == ' ' || *last_new_line == '\t')
            {
                if (*last_new_line == ',')
                {
                    found_comma = 1;
                }
                last_new_line++;
            }
            if (*last_new_line == '\0' || *last_new_line == '\n')
            {
                break;
            }
            if (i != 0 && !found_comma)
            {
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
        if (!parse_single_instruction(name_buffer, o1_buffer, o2_buffer, o3_buffer, &instruction, labels, label_count, current_position))
        {
            free(name_buffer);
            free(o1_buffer);
            free(o2_buffer);
            free(o3_buffer);
            free(code);
            fprintf(stderr, "Invalid instruction format\n");
            return 0;
        }

        current_position += 4;

        if (output != NULL)
        {
            output[count] = instruction;
        }
        count++;
        free(name_buffer);
        free(o1_buffer);
        free(o2_buffer);
        free(o3_buffer);

        while (last_new_line < next_newline)
        {
            if (*last_new_line != '\n' && *last_new_line != '\0')
            {
                free(code);
                return 0;
            }
            last_new_line++;
        }

        if (*next_newline == '\0')
        {
            break;
        }

        last_new_line = next_newline + 1;
    }

    // free the heap section for labels
    for (size_t i = 0; i < label_count; i++)
    {
        free(labels[i].name);
    }

    free(labels);

    free(code);
    return count;
}