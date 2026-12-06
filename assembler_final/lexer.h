// Hold global definitions for use in the project

#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define MAX_COM_LEN 26  // Common longest length a label, symbol, or
                        // assembler directive name string can have 
                        // assumes the line has been stripped.
                        // including null (25 chars max)

#define MNEM_LEN 4 // Length of a mnemonic.


// Address modes used across all instructions
// $00 and $0000 used purely as placeholder examples.
typedef enum {
    MODE_IMM,   // immediate            #$00
    MODE_ZP,    // zero page            $00
    MODE_ZPX,   // zero page x          $00,X
    MODE_ZPY,   // zero page y          $00,Y
    MODE_ABS,   // absolute             $0000
    MODE_ABSX,  // absolute x           $0000,X
    MODE_ABSY,  // absolute y           $0000,Y
    MODE_IND,   // indirect             ($0000)
    MODE_INDX,  // pre-inc indirect x   ($00,x)   Worse DirectX?? Michaelsoft Binboes?
    MODE_INDY,  // post-inc indirect y  ($00),y
    MODE_IMP,   // no operand
    MODE_ERROR  // may not be used.
} address_mode;

typedef enum {
    BASE_HEX = 16,
    BASE_BINARY = 2,
    BASE_DECIMAL = 10,
    BASE_ERROR = 0
} base;

typedef enum {
    OPERATION,
    SYMBOL_DEF,
    DIRECTIVE,
    LABEL
} instruction_type; // SPACE_START & COLUMN_1 as intermediate types.
                    // Starting w/ space means must be directive or
                    // instruction, while 

typedef enum {
    VALUE,
    ADDRESS
} arg_type;

// Container for individual instructions
typedef struct {
    char mnemonic[MNEM_LEN];
    address_mode mode;
    uint8_t opcode;
    int line_number; /* Immutable instruction table leaves this blank;
                        individual tokens will copy template and add line num */
} instruction;

// User symbol (e.g. PORTB = $6000)
typedef struct {
    char name[MAX_COM_LEN];
    uint16_t value;
} symbol;

// Labels
typedef struct {
    char name[MAX_COM_LEN];
    uint16_t location;
} label;

// Union for pointer type directive.
// Void because directives take string or value args
typedef void * directive_arg;

// typedef struct {
//     uint8_t *memory_array;
//     uint16_t program_counter;

// } out_file_buffer;

// Assembler directives. Will be supported later.
typedef struct {
    char direc_name[MAX_COM_LEN];
    directive_arg parameter_table;
    int line_number; /* Same case as instruction table */
} directive;

extern const instruction inst_table[]; // stores all possible instructions and opcodes
                                       // with their corresponding modes and syntax

typedef enum {
    LINE,
    NEXT_STATE, // next statement
} find_type;

char *find(char *cursor, find_type mode);

char *strip(char *cursor);

int check_table(char *in_name, label *table, int table_size);

char *extract_string(char *cursor, char *buffer, int size_buffer);

char *determine_address_mode(char *cursor, instruction *instruction_buffer);

int extract_value(char *cursor, char **new_cursor, base *output_base);

int count_digits(char *cursor);

int get_opcode(instruction *instruction_buffer);

uint8_t get_instruction_size(address_mode mode);

bool write_instruction(instruction *in_instruction, int inst_value, FILE *out_file);

void program_failure(FILE *dest_file, char *file_name);

#endif