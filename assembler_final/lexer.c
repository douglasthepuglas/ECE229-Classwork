// Common functions

#include "lexer.h"
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

const instruction inst_table[] = {
    // Commented entries are illegal modes for debugging purposes.
    {.mnemonic = "LDA", .mode = MODE_IMM,  .opcode = 0xA9},
    {.mnemonic = "LDA", .mode = MODE_ZP,   .opcode = 0xA5},
    {.mnemonic = "LDA", .mode = MODE_ZPX,  .opcode = 0xB5},
    // {.mnemonic = "LDA", .mode = MODE_ZPY,  .opcode = 0x00},
    {.mnemonic = "LDA", .mode = MODE_ABS,  .opcode = 0xAD},
    {.mnemonic = "LDA", .mode = MODE_ABSX, .opcode = 0XBD},
    {.mnemonic = "LDA", .mode = MODE_ABSY, .opcode = 0XB9},
    {.mnemonic = "LDA", .mode = MODE_INDX, .opcode = 0xA1},
    {.mnemonic = "LDA", .mode = MODE_INDY, .opcode = 0xB1},
    // {.mnemonic = "LDA", .mode = MODE_IMP, .opcode = 0xFE},   

// Further values are placeholders until modified for more instructions
//    instruction{.mnemonic = "LDA", .mode = MODE_IMM, .opcode = 0xA9},
//    instruction{.mnemonic = "LDA", .mode = MODE_IMM, .opcode = 0xA9},
//    instruction{.mnemonic = "LDA", .mode = MODE_IMM, .opcode = 0xA9},
    {.mnemonic = "", .mode = 0, .opcode = 0} // terminator
};

char *find(char *_cursor, find_type mode) {
    switch (mode) {
        case LINE: {
            while(1) {
                if (*_cursor == '\n') { ++_cursor; break; }
                if (*_cursor == '\0') { return NULL; }
                ++_cursor;
            }

            if (*_cursor != '\0') {
                return (_cursor);
            }
            return NULL;
        }

        case NEXT_STATE: {
            while(1) {
                if (*_cursor == '\0') {return NULL;} // Catch EOF before its returned
                if (isalpha(*_cursor) && !strchr(" \t", *_cursor)) {return _cursor;}
                ++_cursor;
            }
        }

        default: {
            return NULL;
        }
    }
}

char *strip(char *cursor) {
    while (strchr(" \t", *cursor)) {
        cursor++;
    }
    return cursor;
}

// Dump the string for the operation/directive into buffer
// Name will enter the same buffer pointer as supplied while 
// function returns the pointer to keep track of location.
char *extract_string(char *cursor, char *buffer, int size_buffer) {
    int length_string = 0; // No need to return
    char *temp_cursor = cursor;
    for (; isalpha(*temp_cursor); ++temp_cursor) {++length_string;}
    if (length_string < size_buffer) {
        for (int i = 0; i < length_string; ++i) {
            buffer[i] = cursor[i];
        }
        buffer[length_string] = '\0';
        return cursor + length_string;
    }
    buffer = NULL;
    return NULL;
}

int count_digits(char *cursor) {
    int count = 0;
    while (isxdigit((unsigned char)*cursor)) {
        ++cursor;
        ++count;
        if (count > 16) {
            return -1;
        }
    }

    return count;
}

int check_table(char *in_name, label *table, int table_size) {
    // Outputs program counter location to be cast to uint16_t
    // or -1 if not found.
    for (int i = 0; i < table_size; ++i) {
        if (*table[i].name == '\0') {
            break;
        }

        if (strcmp(table[i].name, in_name)) {
            return table[i].location; // implicit cast uint16_t to int
                                      // because function must return -1
                                      // for error.
        }
    }
    
    return -1; // Does not exist.
}

int extract_value(char *cursor, char **new_cursor, base *output_base) {
    if (cursor == NULL) {
        printf("died at top extract_value.\n\n"); 
        return -1;
    }

    char *tmp_cursor = cursor; 
    bool prefix = false;

    if (!isxdigit((unsigned char)*tmp_cursor)) { 
        ++tmp_cursor; prefix = true;
    }

    int count = 0;
    char str_value_buffer[MAX_COM_LEN];

    while (isxdigit((unsigned char)*tmp_cursor)) {
        ++tmp_cursor;
        ++count;
        if (count > 16) {
            return -1;
        }
    }
    --tmp_cursor;

    for (int i = 0; i < count; ++i) {
        str_value_buffer[i] = cursor[i + prefix];
    }
    str_value_buffer[count] = '\0';
    // Terminated value string should now be in buffer.


    long val_extracted;
    *output_base = BASE_DECIMAL; // Default in case of decimal
    switch (*cursor) {
        case '$': {
            *output_base = BASE_HEX;
            break;
        }    
        case '%': {
            *output_base = BASE_BINARY;
            break;
        }
    }

    val_extracted = strtol(str_value_buffer, NULL, *output_base);
    if (val_extracted > 0xFFFF) {
        return -1;
    }

    *new_cursor = (cursor + count + prefix);

    return (val_extracted);
}

char *determine_address_mode(char *cursor, instruction *instruction_buffer) {
    char *temp_cursor; // This function calls extract value which requires a char**
                       // to output a new cursor, but we want to keep the cursor 
                       // at wherever it was passed in offset only by one char
                       // if applicable (i.e. '#' or '(' )
    int argument_val;
    base argument_base;

    // Check if no argument
    if (!strchr("#%%$(", *cursor) && !isxdigit(*cursor)) {
        instruction_buffer -> mode = MODE_IMP;
        return cursor;
    }

    // Check if immediate
    if (*cursor == '#' && (extract_value(cursor + 1, &temp_cursor, &argument_base) <= 0xFF)) {
        instruction_buffer -> mode = MODE_IMM;
        ++cursor;
        return cursor;
    }

    // Check if indirect
    if (*cursor == '('){
        ++cursor;
        argument_val = extract_value(cursor, &temp_cursor, &argument_base);
        if (argument_val < 0) {
            return NULL;
        }

        if (argument_val > 0xFF) {
            instruction_buffer -> mode = MODE_IND;
            return cursor;
        }

        // cursor here can only be on a ',' or ')' unless error
        // If comma, address mode can only be indirect x (i.e. ($00,x) )
        if (*temp_cursor == ',' && toupper(temp_cursor[1]) == 'X' && temp_cursor[2] == ')') { 
            instruction_buffer -> mode = MODE_INDX;
            return cursor;
        }

        // Likewise, must be indirect y if '0' (i.e. ($00),y )
        if (*temp_cursor == ')' && temp_cursor[1] == ',' && toupper(temp_cursor[2]) == 'Y') {
            instruction_buffer -> mode = MODE_INDY;
            return cursor;
        }

        // If not valid indirect mode, return error.
        printf("it bad");
        return NULL;
    }

    // At this point, argument must start directly with a value
    argument_val = extract_value(cursor, &temp_cursor, &argument_base);
    if (argument_val <= 0) {
        printf("died at arg_val check\n\n\n");
        return NULL;
    }

    if (argument_val > 0xFF) {
        if (*temp_cursor != ',' && strchr("\n \t", *temp_cursor)) {
            instruction_buffer -> mode = MODE_ABS;
            return cursor;
        }

        ++temp_cursor;
        
        switch (toupper(*temp_cursor)) {
            case 'X': {
                instruction_buffer -> mode = MODE_ABSX;
                return cursor;
            }

            case 'Y': {
                instruction_buffer -> mode = MODE_ABSY;
                return cursor;
            }
        }
    }

    if (*temp_cursor == ',') {
        switch (toupper(temp_cursor[1])) {
            case 'X': {
                instruction_buffer -> mode = MODE_ZPX;
                return cursor;
            }

            case 'Y': {
                instruction_buffer -> mode = MODE_ZPY;
                return cursor;
            }
        }
    }
    instruction_buffer -> mode = MODE_ZP;
    return cursor;
    // Failsafe return error if program somehow reaches here.
    return NULL;
}

int get_opcode(instruction *instruction_buffer) {
    int i = 0;
    for (int i = 0; i < MNEM_LEN; ++i) {
        instruction_buffer->mnemonic[i] = toupper(instruction_buffer->mnemonic[i]);
    }

    printf("Line number at get_opcode: [%d]\n", instruction_buffer->line_number);
    while (*inst_table[i].mnemonic != '\0') {
        if (strstr(inst_table[i].mnemonic, instruction_buffer -> mnemonic) //...
          && inst_table[i].mode == instruction_buffer -> mode) {
        return inst_table[i].opcode;
        }

        ++i;
    }
    return -1; // Error.
}

uint8_t get_instruction_size(address_mode mode) {
    // I discovered this type of code structure and got very excited.
    // It was probably in lecture while I wasn't paying attention, but 
    // I digress.
    switch (mode) {
        case MODE_IMP:
            return 1;
        case MODE_IMM:
        case MODE_ZP:
        case MODE_ZPX:
        case MODE_ZPY:
        case MODE_INDX:
        case MODE_INDY:
            return 2;
        case MODE_ABS:
        case MODE_ABSX:
        case MODE_ABSY:
        case MODE_IND:
            return 3;
        default: 
            return 0;
    }
}

bool write_instruction(instruction *in_instruction, int inst_value, FILE *out_file) {
    if (fwrite(&(in_instruction->opcode), 1, 1, out_file) != 1) {
        return false;
    }

    uint8_t inst_size = get_instruction_size(in_instruction->mode);
    if (inst_size >= 2) {
        uint8_t low_byte = (uint8_t)inst_value;
        if (!fwrite(&low_byte, 1, 1, out_file)) {
            return false;
        }
    }

    if (inst_size == 3) {
        uint8_t high_byte = (uint8_t)(inst_value >> 8);
        if (!fwrite(&high_byte, 1, 1, out_file)) {
            return false;
        }
    }

    return true; 
}

void program_failure(FILE *dest_file, char *file_name) {
    fclose(dest_file);
    remove(file_name);
    printf("\"%s\" deleted.\n\n", file_name);
}

// uint16_t 

//sd