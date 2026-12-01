// Common functions

#include "parser.h"
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

const instruction inst_table[] = {
    {.mnemonic = "LDA", .mode = MODE_IMM,  .opcode = 0xA9},
    {.mnemonic = "LDA", .mode = MODE_ZP,   .opcode = 0xA5},
    {.mnemonic = "LDA", .mode = MODE_ZPX,  .opcode = 0xB5},
    {.mnemonic = "LDA", .mode = MODE_ABS,  .opcode = 0xAD},
    {.mnemonic = "LDA", .mode = MODE_ABSX, .opcode = 0XBD},
    {.mnemonic = "LDA", .mode = MODE_ABSY, .opcode = 0XB9},
    {.mnemonic = "LDA", .mode = MODE_INDX, .opcode = 0xA1},
    {.mnemonic = "LDA", .mode = MODE_IMM,  .opcode = 0xA9},

// Further values are placeholders until modified for more instructions
//    instruction{.mnemonic = "LDA", .mode = MODE_IMM, .opcode = 0xA9},
//    instruction{.mnemonic = "LDA", .mode = MODE_IMM, .opcode = 0xA9},
//    instruction{.mnemonic = "LDA", .mode = MODE_IMM, .opcode = 0xA9},
};

char *find(char *_cursor, find_type mode) {
    switch (mode) {
        case LINE: {
            while(1) {
                if (*_cursor == '\n') { ++_cursor; break; }
                if (*_cursor == '\0') { return NULL; }
                ++_cursor;
            }

            // printf("Cursor char after finding newline: [%c]\n", *_cursor); 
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
char *extract_string(char *cursor, char *buffer) {
    int length_string = 0; // No need to return
    char *temp_cursor = cursor;
    for (; isalpha(*temp_cursor); ++temp_cursor) {++length_string;}
    if (length_string < MAX_COM_LEN) {
        for (int i = 0; i < length_string; ++i) {
            buffer[i] = cursor[i];
        }
        buffer[length_string] = '\0';
        //printf("%s", buffer);
        return cursor + length_string;
    }
    buffer = NULL;
    return NULL;
}

uint16_t extract_value(char *cursor, uint16_t **new_cursor) {
    char *tmp_cursor = cursor; 
    bool prefix = false;

    // #ifdef DEBUG
    // printf("first char: [%c] hex: %02x\n", *tmp_cursor, (unsigned char)*tmp_cursor);
    // #endif
    if (!isxdigit((unsigned char)*tmp_cursor)) { 
        ++tmp_cursor; prefix = true;
    }

    int count = 0;
    char str_value_buffer[MAX_COM_LEN];

    // #ifdef DEBUG
    // printf("tmp_cursor on entry to while: [%s]\n", tmp_cursor);
    // #endif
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

    // #ifdef DEBUG
    // printf("%d\n\n", count);
    // #endif
    uint16_t val_extracted;
    int number_base = 10; // Default in case of decimal
    switch (*cursor) {
        case '$': {
            number_base = 16;
            break;
        }    
        case '%': {
            number_base = 2;
            break;
        }
        default: {
            return(EXIT_FAILURE);
        }
    }
    // printf("str_value_buffer contents: [%s]\n\n", str_value_buffer);
    val_extracted = strtol(str_value_buffer, NULL, number_base);

    *new_cursor = (uint16_t *)(cursor + count + 1);
    //printf("%d\n", val_extracted);
    return (val_extracted);
}

// uint16_t 

//sd