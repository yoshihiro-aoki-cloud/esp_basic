#include "debug.h"
#ifdef DEBUG_FLAG

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <WiFi.h>
#include "common.h"
#include "error_code.h"
#include "statement_code.h"

/*
 * デバッグ用フック
 */
void command_debug(void){
  //print_statement_list();
  dump_memory("Memory", memory[current_client_number].program_memory, memory[current_client_number].program_last_pos);
  dump_variable("Variable");
  dump_stack("Stack");
}

/*
 * デバッグ用・メモリダンプ
 */
void dump_memory(char * message, uint32_t * program_memory, uint32_t memory_size){
  Serial.printf("%s:\n", message);
  for(uint32_t index=0; index<memory_size; index++){
    Serial.printf("%3d:%08X\n", index, program_memory[index]);
  }
}

/*
 * デバッグ用・変数リスト
 */
void dump_variable(char * message){
  MEMORY *M = &(memory[current_client_number]);

  Serial.printf("%s:\n", message);
  for(uint32_t index=0; index<M->variable_last_pos; index++){
    Serial.printf("%3d:%08X\n", index, M->variable_memory[index]);
  }
}

void dump_stack(char *message){
  MEMORY *M = &(memory[current_client_number]);

  Serial.printf("%s:\n", message);
  for(uint32_t index=0; index<M->stack_last_pos; index++){
    Serial.printf("%3d:%08X\n", index, M->stack_memory[index]);
  }
}

/*
 * デバッグ用・ステートメントリストの表示
 */
void print_statement_list(void){
  for(uint32_t index=0; index<size_of_statement_list; index++){
    Serial.printf("%d, %s\n", statement_list[index].code, statement_list[index].name);
  }
}

/*
 *
 */
void print_accumulator(ACCUMULATOR *acc){
  MEMORY *M = &(memory[current_client_number]);

  if(M->calculation_mode==CALCULATION_MODE_INT)     Serial.printf("acc(int):%d, %d\n", acc[0].i, acc[1].i);
  if(M->calculation_mode==CALCULATION_MODE_FLOAT)   Serial.printf("acc(float):%f, %f\n", acc[0].f, acc[1].f);
  if(M->calculation_mode==CALCULATION_MODE_DOUBLE)  Serial.printf("acc(double):%f, %f\n", acc[0].d, acc[1].d);
}

#endif
