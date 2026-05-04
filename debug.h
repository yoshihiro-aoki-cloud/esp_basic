#pragma once

#define DEBUG_FLAG

void command_debug(void);
void dump_memory(char * message, uint32_t * program_memory, uint32_t memory_size);
void dump_variable(char * message);
void print_statement_list(void);
void print_accumulator(ACCUMULATOR *acc);
