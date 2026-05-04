#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include "common.h"
#include "error_code.h"
#include "statement_code.h"
#include "debug.h"

#define STACK_SIZE_UINT32   1
#define STACK_SIZE_INT32    1
#define STACK_SIZE_FLOAT    1
#define STACK_SIZE_DOUBLE   2

MEMORY memory[MAXIMUM_TELNET_CONNECTION];

bool is_match_variable_name(char * variable_ptr, char *name, char id);

/*
 * メモリの確保を行う
 */
uint32_t allocate_basic_memory(size_t program_size, size_t variable_size, size_t stack_size, size_t string_size){
  MEMORY *M = &(memory[current_client_number]);
  uint32_t * program_memory;
  uint32_t * variable_memory;
  uint32_t * stack_memory;
  char * string_memory;

  // プログラム・メモリの確保
  program_memory  = (uint32_t *)malloc(program_size*sizeof(uint32_t));
  if(program_memory   == NULL)  goto ERR0;
  // 変数メモリの確保
  variable_memory = (uint32_t *)malloc(variable_size*sizeof(uint32_t));
  if(variable_memory  == NULL)  goto ERR1;
  // スタックメモリの確保
  stack_memory    = (uint32_t *)malloc(stack_size*sizeof(uint32_t));
  if(variable_memory  == NULL)  goto ERR2;
  // 文字用メモリの確保
  string_memory   = (char *)    malloc(string_size*sizeof(char));
  if(string_memory    == NULL)  goto ERR3;

  // プログラム・メモリの初期化
  for(uint32_t address=0; address<program_size; address++)  program_memory[address] = 0;
  program_memory[0] = PROGRAM_EOL;
  M->program_memory    = program_memory;
  M->program_size      = program_size;
  M->program_last_pos  = 0;
  // 変数メモリの初期化
  for(uint32_t address=0; address<variable_size; address++) variable_memory[address] = 0;
  M->variable_memory   = variable_memory;
  M->variable_size     = variable_size;
  M->variable_last_pos = 0;
  // スタック・メモリの初期化
  for(uint32_t address=0; address<stack_size; address++) variable_memory[address] = 0;
  M->stack_memory      = stack_memory;
  M->stack_size        = stack_size;
  M->stack_last_pos    = 0;
  // 文字用メモリの初期化
  for(uint32_t address=0; address<string_size; address++)   string_memory[address] = 0;
  M->string_memory     = string_memory;
  M->string_last_pos   = 0;
  M->string_size       = string_size;

  M->error_code = ERROR_NO_ERROR;

  M->is_run = false;
  M->is_quit = false;
  M->is_break = false;
  M->is_prompt_request = true;

  return(0);

ERR3:
  free(stack_memory);
ERR2:
  free(variable_memory);
ERR1:
  free(program_memory);
ERR0:
  return(-1);
}

/*
 * プログラムメモリサイズを変更する。
 */
void realloc_program_memory(size_t new_memory_size){
  MEMORY *M = &(memory[current_client_number]);

  uint32_t * new_program_memory = (uint32_t *)realloc(M->program_memory, new_memory_size*sizeof(uint32_t));
  if(new_program_memory == NULL){
    M->program_memory = new_program_memory;
    M->is_break       = true;
    M->error_code     = ERROR_OUT_OF_MEMORY;
    return;
  }

  M->program_memory = new_program_memory;
  M->program_size   = new_memory_size;
}

/*
 * BASICメモリを解放する。
 */
void free_basic_memory(void){
  MEMORY *M = &(memory[current_client_number]);

  free(M->program_memory);
  free(M->variable_memory);
  free(M->stack_memory);
  free(M->string_memory);
}

/*
 * 数値をスタックに積む
 */
void push_value_to_stack(uint32_t value){ // オーバーロードの符号無し整数型パート
  MEMORY *M = &(memory[current_client_number]);

  if(M->stack_size >= (M->stack_last_pos +STACK_SIZE_UINT32)){
    *((uint32_t *)(&(M->stack_memory[M->stack_last_pos])))  = value;
    M->stack_last_pos += STACK_SIZE_UINT32;
    #ifdef DEBUG_FLAG // デバッグ用 ***************************************
    Serial.printf("Push %4d:%08x\n", M->stack_last_pos, value);
    #endif // ***********************************************************
    return;
  }

ERR0:
  M->is_break=true; M->error_code=ERROR_OUT_OF_MEMORY; return;
}
void push_value_to_stack(int32_t value){  // オーバーロードの符号有り整数型パート
  MEMORY *M = &(memory[current_client_number]);

  if(M->stack_size >= (M->stack_last_pos +STACK_SIZE_INT32)){
    *((int32_t *)(&(M->stack_memory[M->stack_last_pos])))  = value;
    M->stack_last_pos += STACK_SIZE_INT32;
    #ifdef DEBUG_FLAG // デバッグ用 ***************************************
    Serial.printf("Push %4d:%08x\n", M->stack_last_pos, value);
    #endif // ***********************************************************
    return;
  }

ERR0:
  M->is_break=true; M->error_code=ERROR_OUT_OF_MEMORY; return;
}
void push_value_to_stack(float value){    // オーバーロードの単精度実数型のパート
  MEMORY *M = &(memory[current_client_number]);

  if(M->stack_size >= (M->stack_last_pos +STACK_SIZE_FLOAT)){
    *((float *)(&(M->stack_memory[M->stack_last_pos])))  = value;
    M->stack_last_pos += STACK_SIZE_FLOAT;
    #ifdef DEBUG_FLAG // デバッグ用 ***************************************
    Serial.printf("Push %4d:%f\n", M->stack_last_pos, value);
    #endif // ***********************************************************
    return;
  }

ERR0:
  M->is_break=true; M->error_code=ERROR_OUT_OF_MEMORY; return;
}
void push_value_to_stack(double value){   // オーバーロードの倍精度実数型パート
  MEMORY *M = &(memory[current_client_number]);

  if(M->stack_size >= (M->stack_last_pos +STACK_SIZE_DOUBLE)){
    *((double *)(&(M->stack_memory[M->stack_last_pos])))  = value;
    M->stack_last_pos += STACK_SIZE_DOUBLE;
    #ifdef DEBUG_FLAG // デバッグ用 ***************************************
    Serial.printf("Push %4d:%f\n", M->stack_last_pos, value);
    #endif // ***********************************************************
    return;
  }
  
ERR0:
  M->is_break=true; M->error_code=ERROR_OUT_OF_MEMORY; return;
}

/*
 * 数値をスタックから取り出す
 */
void pull_value_from_stack(uint32_t * value){ // オーバーロードの符号無し整数型パート
  MEMORY *M = &(memory[current_client_number]);

  if(M->stack_last_pos >= STACK_SIZE_INT32){
    M->stack_last_pos -= STACK_SIZE_INT32;
    *value = *((uint32_t *)(&(M->stack_memory[M->stack_last_pos])));
    #ifdef DEBUG_FLAG // デバッグ用 ***************************************
    Serial.printf("Pull %4d:%08x\n", M->stack_last_pos, *value);
    #endif // ***********************************************************
    return;
  }

ERR9:
  fatal_error(__func__);
}
void pull_value_from_stack(int32_t * value){  // オーバーロードの符号有り整数型パート
  MEMORY *M = &(memory[current_client_number]);

  if(M->stack_last_pos >= STACK_SIZE_UINT32){
    M->stack_last_pos -= STACK_SIZE_UINT32;
    *value = *((int32_t *)(&(M->stack_memory[M->stack_last_pos])));
    #ifdef DEBUG_FLAG // デバッグ用 ***************************************
    Serial.printf("Pull %4d:%08x\n", M->stack_last_pos, *value);
    #endif // ***********************************************************
    return;
  }

ERR9:
  fatal_error(__func__);
}
void pull_value_from_stack(float * value){    // オーバーロードの単精度実数型のパート
  MEMORY *M = &(memory[current_client_number]);

  if(M->stack_last_pos >= STACK_SIZE_FLOAT){
    M->stack_last_pos -= STACK_SIZE_FLOAT;
    *value = *((float *)(&(M->stack_memory[M->stack_last_pos])));
    #ifdef DEBUG_FLAG // デバッグ用 ***************************************
    Serial.printf("Pull %4d:%f\n", M->stack_last_pos, *value);
    #endif // ***********************************************************
    return;
  }

ERR9:
  fatal_error(__func__);
}
void pull_value_from_stack(double * value){   // オーバーロードの倍精度実数型パート
  MEMORY *M = &(memory[current_client_number]);

  if(M->stack_last_pos >= STACK_SIZE_DOUBLE){
    M->stack_last_pos -= STACK_SIZE_DOUBLE;
    *value = *((double *)(&(M->stack_memory[M->stack_last_pos])));
    #ifdef DEBUG_FLAG // デバッグ用 ***************************************
    Serial.printf("Pull %4d:%f\n", M->stack_last_pos, *value);
    #endif // ***********************************************************
    return;
  }

ERR9:
  fatal_error(__func__);
}

/*
 * メモリサイズの表示
 */
void print_memory_size(void){
  telnet_service[current_client_number].printf("Pro:%d, Var:%d, Sta:%d., Str:%d byte free.\n"
  , memory[current_client_number].program_size*4
  , memory[current_client_number].variable_size*4
  , memory[current_client_number].stack_size*4
  , memory[current_client_number].string_size);
}
