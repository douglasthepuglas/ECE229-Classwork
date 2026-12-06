/***************************************
 * 6502 Assembler Main
 **************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include "lexer.h"

int main(int argc, char *argv[]) {
    // Error?
    if (argc != 3) {
        printf("%s: Usage: assembler [input_file] [output_file_name] [file_size_bytes]\n\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    FILE *src;  // source .asm file
    FILE *dest; // destination .bin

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

    // Use empty location entries in label table or  
    // first char of symbol name strings to hold null/'\0' as 
    // terminators for later functions.
    for (int i = 0; i < symbols_max; ++i) {
        symbol_table[i].name[0] = '\0';
    }

    // Working instruction buffer to be passed as pointer
    instruction instruction_buffer_location;
    instruction *instruction_buffer = &instruction_buffer_location;

    base value_base_buffer;
    base *value_base = &value_base_buffer;

    src = fopen(argv[1], "r");
    if (src == NULL) {
        printf("Could not locate \"%s\"\n", argv[1]);
        exit(EXIT_FAILURE);
    }

    dest = fopen(argv[2], "wb+");
    if (dest == NULL) {
        printf("Could not create file \"%s\"\n", argv[2]);
        exit(EXIT_FAILURE);
    }

    // NO FILE OPERATIONS IN MY CODE (at least for reading)! 
    // I HATE THEM, so into buffer the file goes.
    fseek(src, 0L, SEEK_END);
    file_size = ftell(src);
    rewind(src);


    char *cursor = malloc(file_size * sizeof(char) + 1); // File buffer. yay
    if (cursor == NULL) {
        printf("Error: Could not allocate memory.\n");
        program_failure(dest, argv[2]);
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

    char *program = cursor; // Create permanent reference to prog start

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
        printf("Line number top: [%d]\n", line_number);

        if (cursor == NULL || *cursor == '\0') {
            printf("Cursor is bleh.\n");
            break;
        }

        // First check: is the first char in this line a label or symbol
        if (isalpha(*cursor)) {
            cursor = extract_string(cursor, buffer, MAX_COM_LEN);
            if (cursor == NULL) {
                printf("Error: line %d, Argument too long.\n", line_number);
                program_failure(dest, argv[2]);
                break;
            }

            // printf("Char at check: [%c]\nCursor position in file: [%d]\n", *cursor, (int)(cursor - program));

            // printf("Current buffer: %s\n", buffer);
            if (*cursor == ':') {
                // type_flag = LABEL;
                char label_name_buffer[MAX_COM_LEN];

                // Put label name into buffer . . . 
                int char_overflow = snprintf(label_name_buffer, MAX_COM_LEN, "%s", buffer);
                if (char_overflow > MAX_COM_LEN - 1) {
                    printf("Error: Line %d: Label name cannot exceed %d characters.\n", line_number, MAX_COM_LEN);
                    program_failure(dest, argv[2]);
                    break;
                }

                // . . . then check if it exists.  
                int existing_label_location = check_table(label_name_buffer, label_table, labels_max);
                
                // . . . If not, put in table at new entry
                if (existing_label_location == -1) {
                    label_table[num_labels].location = program_counter;
                    ++num_labels;
                }
                
                // label table [n] or symbol table [n] and location populated.
                // Program falls through to the end of the loop and continues 
                // from here.
                // There is an opportunity to optimize this for readibility
                // without excessive nesting with more functions, but I need
                // to get this done first, so that's later.

            } else {
                // type_flag = VALUE;
                // cursor = determine_address_mode(cursor, instruction_buffer);
                if (cursor == NULL) {
                    printf("Error: Line %d. Invalid address mode.\n\n", line_number);
                }

                cursor = strip(cursor);
                ++cursor;
                cursor = strip(cursor);
                char *next;
                char **new_cursor = &next; // Passed to function so function can 
                                           // return more than one value

                // extract_value returns -1 if error, so catch that with int,
                // then recast to uint16_t
                int pre_val_extracted = extract_value(cursor, new_cursor, value_base);
                if (pre_val_extracted < 0) {
                    printf("Error: Line %d: Invalid argument\n", line_number);
                    exit(EXIT_FAILURE);
                } // Valid value recieved, safe to recast
                uint16_t extracted_value = (uint16_t)pre_val_extracted;
                
                // Put symbol into table
                int char_overflow = snprintf(symbol_table[num_symbols].name, MAX_COM_LEN, "%s", buffer);
                if (char_overflow > MAX_COM_LEN - 1) {
                    printf("Error: Line %d: Symbol name cannot exceed %d characters.\n", line_number, MAX_COM_LEN);
                    exit(EXIT_FAILURE);
                }
                symbol_table[num_symbols].value = extracted_value;

                ++num_symbols;
            }

            cursor = find(cursor, LINE);
            ++line_number;


        } else {  // Line must have an opcode or line is blank. 
                  // Opcode must be indented at lest one space or tab
            cursor = strip(cursor);
            if (isalpha(*cursor)) {
                instruction_buffer -> line_number = line_number;
                cursor = extract_string(cursor, instruction_buffer -> mnemonic, MNEM_LEN);
                if (cursor == NULL) {
                    printf("Error: Line %d", line_number);
                    program_failure(dest, argv[2]);
                    break;
                }

                char *next;
                char **new_cursor = &next;
                cursor = strip(cursor);
                cursor = determine_address_mode(cursor, instruction_buffer);
                int inst_opcode = get_opcode(instruction_buffer);
                if (inst_opcode < 0) {
                    printf("Error: line %d: invalid instruction\n\n", line_number);
                    program_failure(dest, argv[2]);
                    break;
                }

                instruction_buffer -> opcode = (uint8_t)inst_opcode;
                // printf("Found opcode: %X\n", instruction_buffer -> opcode);
                int inst_value = extract_value(cursor, new_cursor, value_base); // may change this wording
                if (inst_value < 0) {
                    printf("Error: line %d: invalid instruction\n\n", line_number);
                    program_failure(dest, argv[2]);
                    break;
                }

                bool inst_written_flag = write_instruction(instruction_buffer, inst_value, dest);
                if (inst_written_flag == false) {
                    printf("Error: Line %d: Instruction failed to write. " // . . .
                           "Not indicative of valid instruction, odd error.\n\n", line_number);
                    program_failure(dest, argv[2]);
                    break;
                }

                ++line_number;
                cursor = find(cursor, LINE);
                program_counter += get_instruction_size(instruction_buffer -> mode);

            } else { // line is blank or a comment. Move past
                cursor = find(cursor, LINE);
                ++line_number;
            }
        }
        printf("Program Counter after line read: %x\n\n", program_counter);
    }

/* Clean up memory ==================================================== */
    free(program);
    free(label_table);
    free(symbol_table);

    return 0;
}

//sss