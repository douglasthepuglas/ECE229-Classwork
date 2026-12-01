/***************************************
 * 6502 Assembler Main
 **************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "parser.h"

int main(int argc, char *argv[]) {
    FILE *src;  // source .asm file
    //FILE *dest; // destination .bin

    // Pointer to program start declared later as const; MUST HOLD ONTO THIS
    long     file_size;
    char     buffer[MAX_COM_LEN]; // common buffer
    int      line_number = 1;
    uint16_t program_counter = 0x8000;

    // Symbol and label tables (e.g. PORTB = $00 or LOOP: respectively)
    // These max values will increment & realloc if table fills.
    int     symbols_max  = 50; 
    int     labels_max   = 50;
    symbol *symbol_table = malloc(symbols_max * sizeof(symbol));
    label  *label_table  = malloc(labels_max * sizeof(label));
    int     num_symbols  = 0; // keep track of numbers of each to know when full
    int     num_labels   = 0; // (cont) and indices in list

    // Working instruction buffer to be passed as po
    instruction instruction_buffer_location;
    instruction *instruction_buffer = &instruction_buffer_location;

    // Error?
    if (argc == 1) {
        printf("%s: missing file.\n", argv[0]);
    }

    src = fopen(argv[1], "r");
    if (src == NULL) {
        printf("Could not locate \"%s\"\n", argv[1]);
        exit(EXIT_FAILURE);
    }

    // NO FILE OPERATIONS IN MY CODE! I HATE THEM, so into buffer the file goes.
    fseek(src, 0L, SEEK_END);
    file_size = ftell(src);
    rewind(src);

    char *cursor = malloc(file_size * sizeof(char) + 1); // File buffer. yay
    if (cursor == NULL) {
        printf("Error: Could not allocate memory.\n");
        exit(EXIT_FAILURE);
    }

    // #ifdef DEBUG
    // for (int i = 0; i < file_size; ++i) {
    //     printf("%c", program[i]);
    // }
    // #endif

    printf("File_size: %ld\n", file_size);
    fread(cursor, sizeof(char), file_size, src);
    cursor[file_size] = '\0';

    fclose(src);

    const char *program = cursor; // Create permanent reference to prog start

    // Print a few test chars to see if functions work
    // #ifdef DEBUG
    // printf("%c\n", *cursor);
    // cursor = find(cursor, LINE);
    // printf("%c\n", *cursor);
    // #endif

    // Current State: Cursor is now at the start of the file
    //
    // Check what type of line the assembler is about to parse.
    // *the following lines assume no error, but that'll be addressed
    //      -If the first character of a line is whitespace, must be instruction
    //        or . directive
    //      -If first char is alpha, line must be either a label or symbol
    //          -Therefore, load remaining chars in string into buffer until
    //           one of two cases:
    //              1. Whitespace OR =: skip whitespace until =, store following
    //                 value and string in symbol table.
    //              2. (:): store following string until whitespace or \n in
    //                 label table
    // Check for errors at intersection points between checking for different
    // char types

    // Finally, the main loop
    while (1) {
        // This is done before the line is stripped
        // printf("Line number: [%d]\n", line_number);
        instruction_type type_flag;

        if (cursor == NULL || *cursor == '\0') {
            printf("Cursor is bleh.\n");
            break;
        }
        // printf("top of loop, cursor: [%c]\n", *cursor);

        if (isalpha(*cursor)) {
            cursor = extract_string(cursor, buffer, MAX_COM_LEN);
            if (cursor == NULL) {
                printf("Error: line %d, Argument too long.\n", line_number);
                break;
            }

            // printf("Char at check: [%c]\nCursor position in file: [%d]\n", *cursor, (int)(cursor - program));

            // printf("Current buffer: %s\n", buffer);
            if (*cursor == ':') {
                type_flag = LABEL;

                // Put label name into table
                int char_overflow = snprintf(label_table[num_labels].name, //...
                                    MAX_COM_LEN, "%s", buffer);
                // printf("Overflow value: [%d]\n", char_overflow); 
                // printf("Buffer: [%s]\n", buffer);
                if (char_overflow > MAX_COM_LEN - 1) {
                    printf("Error: Line %d: Label name cannot exceed %d characters.\n", line_number, MAX_COM_LEN);
                    exit(EXIT_FAILURE);
                }

                label_table[num_labels].location = program_counter;
                printf("Label name: %s\n", label_table[num_labels].name);
                ++program_counter;  
                ++num_labels;
                // label table [n] or symbol table [n] and location populated. This section is done

            } else {
                type_flag = VALUE;
                cursor = strip(cursor);
                ++cursor;
                cursor = strip(cursor);
                // printf("cursor before function call: [%c]\n", *cursor);
                uint16_t *next;
                uint16_t **new_cursor = &next; // Passed to function so function can 
                                               // return more than one value
                uint16_t val_extracted = extract_value(cursor, new_cursor);
                // printf("Extracted Value: [%d]\n", val_extracted);
                // printf("cursor after function call: [%c]\n", *cursor);
                
                // Put symbol name into table
                int char_overflow = snprintf(symbol_table[num_symbols].name, //...
                                    MAX_COM_LEN, "%s", buffer);
                if (char_overflow > MAX_COM_LEN - 1) {
                    printf("Error: Line %d: Symbol name cannot exceed %d characters.\n", line_number, MAX_COM_LEN);
                    exit(EXIT_FAILURE);
                }                
            }

            cursor = find(cursor, LINE);
            ++line_number;
            // printf("cursor [%c]\n", cursor);

        } else { // Line must have an opcode. Must be indented one space or tab
            cursor = strip(cursor);
            if (isalpha(*cursor)) {
                instruction_buffer -> line_number = line_number;
                cursor = extract_string(cursor, instruction_buffer -> mnemonic, MNEM_LEN);
                if (cursor == NULL) {
                    printf("Error: Line %d", line_number);
                    break;
                }

                cursor = strip(cursor);
                //printf("Cursor char after reading mnemonic: [%c]\n", *cursor);
                break;

            } else { // line is blank or a comment. Move past
                cursor = find(cursor, LINE);
                ++line_number;
            }
        }
    }

/* Clean up memory ====================================================*/
    // free(program);
    // free(inst_table);
    // free(label_table);
    // free(symbol_table);

    return 0;
}

//sss