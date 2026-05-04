#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <math.h>
#include <WiFi.h>
#include "common.h"
#include "statement_code.h"
#include "error_code.h"
#include "debug.h"

void store_string_variable(char * variable_name, char * string_data){
  MEMORY *M = &(memory[current_client_number]);
  ACCUMULATOR variable_temp;
  uint32_t previous_string_pos    = variable_temp.s[VARIABLE_STRING_POS];
  uint32_t previous_string_length = variable_temp.s[VARIABLE_STRING_LENGTH];
  bool     is_move_string_buffer  = true;
  if((previous_string_pos==0) || (previous_string_length!=strlen(string_data))){
    variable_temp.s[VARIABLE_STRING_POS] = M->string_last_pos;
    is_move_string_buffer = false;
  }
  uint32_t pos=0;
  while(string_data[pos]!='\0'){
    M->string_memory[(M->string_last_pos)++] = string_data[pos++];
  }
  variable_temp.s[VARIABLE_STRING_LENGTH] = pos;
  // バッファ・メモリ移動のシーケンス

  uint32_t variable_index = register_variable_to_memory(variable_name, VARIABLE_TYPE_STRING);
  write_to_variable_memory(variable_index, variable_temp);
}

/*
 * ダブル・クォテーションで包まれた文字列をchar *にコピーする。
 */
void copy_basic_string(STRING_BUFFER *buffer, char *string, uint32_t *copy_length){
  MEMORY *M = &(memory[current_client_number]);
  uint32_t pos;
  for(pos=0; string[pos]!='"'; pos++){
    if((buffer->length + pos) >= BASIC_STRING_MAX_LENGTH) goto ERR0;
    buffer->string[buffer->length + pos] = string[pos];
  }
  buffer->length += pos;
  *copy_length = pos;

  return;

ERR0:
  Serial.printf("Error 1:%s\n", __func__);
  M->is_break=true; M->error_code=ERROR_OUT_OF_STING_SPACE; return;
}

/*
 * char *の文字列をストリング・バッファへコピーする。
 */
char * basic_string_to_string(char * string){
  int32_t i;
  for(i=0; i<string_buffer[0].length; i++){
    string[i] = string_buffer[0].string[i];
  }
  string[i] = '\0';

  return(string);
}