#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <WiFi.h>
#include "common.h"
#include "error_code.h"

ERROR_LIST error_list[] = {
  ERROR_SYNTAX_ERROR,           "Syntax error",
  ERROR_OUT_OF_MEMORY,          "Out of memory",
  ERROR_UNDEFINED_LINE_NUMBER,  "Undefined line number",
  ERROR_OUT_OF_MEMORY,          "Out of memory",
  ERROR_SUBSCRIPT_OUT_OF_RANGE, "Subscript out of range",
  ERROR_STACK_UNDERFLOW,        "Stack underflow",
  ERROR_OUT_OF_STING_SPACE,     "Out of string space",
  ERROR_FILE_NOT_FOUND,         "File not found",
  ERROR_DEVICE_IO_ERROR,        "Device I/O error",
  ERROR_FILE_IS_NOT_DIRECTORY,  "File is not directory",
  ERROR_TYPE_MISMATCH,          "Type mismatch",
  ERROR_BREAK,                  "Break"
};
uint32_t size_of_error_list=sizeof(error_list)/sizeof(ERROR_LIST);

/*
 * エラーメッセージの表示
 */
void print_basic_error_message(void){
  MEMORY *M = &(memory[current_client_number]);
  if(M->is_direct_statement){
    telnet_service[current_client_number].printf("%s.\n", basic_error_code_to_message());
  }
  else{
    telnet_service[current_client_number].printf("%s in %d.\n", basic_error_code_to_message(), M->line_number);
  }

  M->error_code = ERROR_NO_ERROR;
}

/*
 * エラーコードをメッセージに変換する
 */
char * basic_error_code_to_message(void){
  MEMORY *M = &(memory[current_client_number]);
  for(uint32_t index=0; index<size_of_error_list; index++){
    if(error_list[index].code == M->error_code)  return(error_list[index].message);
  }

  fatal_error("Error message not registered.");
}

/*
 * 致命的エラーの処理
 */
void fatal_error(const char * fatal_error_message){
  Serial.printf("FATAL ERROR:%s.\n", fatal_error_message);
  telnet_service[current_client_number].printf("FATAL ERROR:%s.\n", fatal_error_message);

  exit(-1);
}