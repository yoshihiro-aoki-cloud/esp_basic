#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <WiFi.h>
#include "common.h"
#include "statement_code.h"
#include "error_code.h"
#include "debug.h"

uint32_t register_variable_to_memory(char *variable_name, char variable_type);
uint32_t search_variable_from_memory(char *variable_name, char variable_type);
bool is_match_variable_name(char * variable_ptr, char *name, char id);
uint32_t to_variable_id(char variable_type);
uint32_t to_variable_size(uint32_t variable_id);
uint32_t to_variable_size(char variable_type);
uint32_t to_calculation_mode(uint32_t variable_id);
uint32_t to_calculation_mode(char variable_type);

/*
 * 変数の代入を行う。
 */
void variable_assignment(void){
  MEMORY *M = &(memory[current_client_number]);
  char variable_name[VARIABLE_NAME_MAX_LENGTH+1];
  char variable_type;
  ACCUMULATOR value;

  read_variable_name(variable_name, &variable_type);  // プログラム・メモリから変数名を読み出す。
  uint32_t variable_index = register_variable_to_memory(variable_name, variable_type); if(M->is_break) return;

  if(is_error_by_space_check()) goto ERR0;  // スペースのチェック

  if(*(M->program_counter) != OPERATOR_EQUAL) goto ERR0; //　イコールのチェック
  M->program_counter += 1;

  bracket_nesting = 0;
  M->calculation_mode = to_calculation_mode(variable_type);
  calculate_formula();
  write_to_variable_memory(variable_index, acc[0]);

  return;

ERR0:
  Serial.printf("Error:%s\n", __func__);
  M->is_break=true; M->error_code=ERROR_SYNTAX_ERROR; return;
}

/*
 * 数値を変数メモリにコピーする。
 * variable_index : 示すインデックスの先頭"VARIABLE_NAME_UINT32_SIZE"(通常2)個の配列が変数名、
 * 続くデータに数値が入る。
 */
void write_to_variable_memory(uint32_t variable_index, ACCUMULATOR value){
  MEMORY *M = &(memory[current_client_number]);
  char * variable_ptr = (char *)(M->variable_memory + variable_index);

  switch(variable_ptr[VARIABLE_ID_FIELD_POS]){
    case VARIABLE_ID_INT:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    *((int32_t *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)) = value.i; break;
        case CALCULATION_MODE_FLOAT:  *((int32_t *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)) = value.f; break;
        case CALCULATION_MODE_DOUBLE: *((int32_t *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)) = value.d; break;
        default: fatal_error(__func__);
      }
      break;
    case VARIABLE_ID_FLOAT:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    *((float *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)) = value.i; break;
        case CALCULATION_MODE_FLOAT:  *((float *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)) = value.f; break;
        case CALCULATION_MODE_DOUBLE: *((float *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)) = value.d; break;
        default: fatal_error(__func__);
      }
      break;
    case VARIABLE_ID_DOUBLE:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    *((double *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)) = value.i; break;
        case CALCULATION_MODE_FLOAT:  *((double *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)) = value.f; break;
        case CALCULATION_MODE_DOUBLE: *((double *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)) = value.d; break;
        default: fatal_error(__func__);
      }
      break;
    case VARIABLE_ID_STRING:
      M->variable_memory[variable_index + VARIABLE_NAME_UINT32_SIZE + VARIABLE_STRING_POS]    = value.s[VARIABLE_STRING_POS];
      M->variable_memory[variable_index + VARIABLE_NAME_UINT32_SIZE + VARIABLE_STRING_LENGTH] = value.s[VARIABLE_STRING_LENGTH];
      break;
  }
}

/*
 * 変数メモリから数値を読み出す。
 * variable_index : 示すインデックスの先頭"VARIABLE_NAME_UINT32_SIZE"(通常2)個の配列が変数名、
 * 続くデータに数値が入る。
 */
ACCUMULATOR read_from_variable_memory(uint32_t variable_index){
  MEMORY *M = &(memory[current_client_number]);
  char * variable_ptr = (char *)(M->variable_memory + variable_index);
  ACCUMULATOR value;

  switch(variable_ptr[VARIABLE_ID_FIELD_POS]){
    case VARIABLE_ID_INT:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    value.i = *((int32_t *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)); break;
        case CALCULATION_MODE_FLOAT:  value.f = *((int32_t *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)); break;
        case CALCULATION_MODE_DOUBLE: value.d = *((int32_t *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)); break;
        default: fatal_error(__func__);
      }
      break;
    case VARIABLE_ID_FLOAT:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    M->calculation_mode=CALCULATION_MODE_FLOAT;
        case CALCULATION_MODE_FLOAT:  value.f = *((float *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)); break;
        case CALCULATION_MODE_DOUBLE: value.d = *((float *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)); break;
        default: fatal_error(__func__);
      }
      break;
    case VARIABLE_ID_DOUBLE:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:
        case CALCULATION_MODE_FLOAT:  M->calculation_mode=CALCULATION_MODE_DOUBLE;;
        case CALCULATION_MODE_DOUBLE: value.d = *((double *)(M->variable_memory + VARIABLE_NAME_UINT32_SIZE + variable_index)); break;
        default: fatal_error(__func__);
      }
      break;
  }

  return(value);
}

/*
 * 変数名をメモリに登録して登録したindex#を返す。すでに登録済みなら登録されているindex#を返す。
 */
uint32_t register_variable_to_memory(char *variable_name, char variable_type){
  MEMORY *M = &(memory[current_client_number]);
  
  uint32_t variable_index = search_variable_from_memory(variable_name, variable_type);
  if(variable_index == VARIABLE_NAME_NOT_FOUND){  // 変数メモリに登録が無かったら
    variable_index  = M->variable_last_pos; // 変数メモリの最後を選択。
    uint32_t variable_size  = to_variable_size(variable_type);
    uint32_t variable_id    = to_variable_id(variable_type);

    if((M->variable_last_pos+VARIABLE_NAME_UINT32_SIZE+variable_size) >= M->variable_size)  goto ERR0;  // メモリオーバー

    char * name     = (char *)&(M->variable_memory[M->variable_last_pos]);
    bool   is_eol   = false;
    for(uint32_t index=0; index<VARIABLE_NAME_MAX_LENGTH; index++){
      if(variable_name[index] == '\0')  is_eol = true;
      name[index+VARIABLE_NAME_FIELD_POS] = is_eol ? '\0' : variable_name[index]; // 変数名をメモリへコピー
    }

    char * variable_top_ptr                 = (char *)((M->variable_memory) + variable_index);
    variable_top_ptr[VARIABLE_ID_FIELD_POS] = variable_id;
    uint32_t * value_ptr                    = (M->variable_memory) + variable_index + VARIABLE_NAME_UINT32_SIZE;
    for(uint32_t i=0; i<variable_size; i++) value_ptr[i] = 0;
    M->variable_last_pos += (VARIABLE_NAME_UINT32_SIZE+variable_size);  
  }
  return(variable_index);

ERR0:
  M->is_break=true; M->error_code=ERROR_OUT_OF_MEMORY; return(VARIABLE_NAME_NOT_FOUND);
}

/*
 * 変数メモリに登録されている変数名を検索する。無ければVARIABLE_NAME_NOT_FOUNDを返す。
 */
uint32_t search_variable_from_memory(char *variable_name, char variable_type){
  MEMORY *M = &(memory[current_client_number]);
  uint32_t variable_size  = to_variable_size(variable_type);
  uint32_t variable_id    = to_variable_id(variable_type);
  for(uint32_t index=0; index < M->variable_last_pos;){
    char * variable_ptr = (char *)(M->variable_memory + index);
    if(is_match_variable_name(variable_ptr, variable_name, variable_id)){
      return(index);
    }
    uint32_t variable_id = variable_ptr[VARIABLE_ID_FIELD_POS];
    index += VARIABLE_NAME_UINT32_SIZE + to_variable_size(variable_id);
  }

  return(VARIABLE_NAME_NOT_FOUND);
}

/*
 * 指定した変数と変数エリアに登録されている変数を比較する。
 */
bool is_match_variable_name(char * variable_ptr, char *name, char id){
  bool is_found = true;
  if(variable_ptr[VARIABLE_ID_FIELD_POS] == id){
    for(uint32_t index=0; (index<VARIABLE_NAME_MAX_LENGTH) && (name[index]!='\0'); index++){
      if(variable_ptr[VARIABLE_NAME_FIELD_POS+index] != name[index])  return(false);
    }
    return(true);
  }

  return(false);
}

void promote_calculation_mode_by_variable_id(uint32_t variable_id){
  MEMORY *M = &(memory[current_client_number]);
  switch(variable_id){
    case VARIABLE_ID_FLOAT:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:
          M->calculation_mode=CALCULATION_MODE_FLOAT;
          break;
      }
      break;
    case VARIABLE_ID_DOUBLE:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:
        case CALCULATION_MODE_FLOAT:
          M->calculation_mode=CALCULATION_MODE_DOUBLE;
          break;
      }
      break;
  }
}

/*
 * Variable idを求める。
 */
uint32_t to_variable_id(char variable_type){
  switch(variable_type){
    case VARIABLE_TYPE_INT:     return(VARIABLE_ID_INT);
    case VARIABLE_TYPE_NON:
    case VARIABLE_TYPE_FLOAT:   return(VARIABLE_ID_FLOAT);
    case VARIABLE_TYPE_DOUBLE:  return(VARIABLE_ID_DOUBLE);
    case VARIABLE_TYPE_STRING:  return(VARIABLE_ID_STRING);
  }
  Serial.printf("Error 1:%s\n", __func__);
  fatal_error(__func__);
}

/*
 * 変数サイズを調べる。
 */
uint32_t to_variable_size(uint32_t variable_id){
  switch(variable_id){
    case VARIABLE_ID_INT:     return(VARIABLE_SIZE_INT);
    case VARIABLE_ID_FLOAT:   return(VARIABLE_SIZE_FLOAT);
    case VARIABLE_ID_DOUBLE:  return(VARIABLE_SIZE_DOUBLE);
    case VARIABLE_ID_STRING:  return(VARIABLE_SIZE_STRING);
  }
  Serial.printf("Error 2:%s\n", __func__);
  fatal_error(__func__);
}
uint32_t to_variable_size(char variable_type){
  switch(variable_type){
    case VARIABLE_TYPE_INT:     return(VARIABLE_SIZE_INT);
    case VARIABLE_TYPE_NON:
    case VARIABLE_TYPE_FLOAT:   return(VARIABLE_SIZE_FLOAT);
    case VARIABLE_TYPE_DOUBLE:  return(VARIABLE_SIZE_DOUBLE);
    case VARIABLE_TYPE_STRING:  return(VARIABLE_SIZE_STRING);
  }
  Serial.printf("Error 3:%s\n", __func__);
  fatal_error(__func__);
}

/*
 * Calculation modeを調べる。
 */
uint32_t to_calculation_mode(uint32_t variable_id){
  switch(variable_id){
    case VARIABLE_ID_INT:     return(CALCULATION_MODE_INT);
    case VARIABLE_ID_FLOAT:   return(CALCULATION_MODE_FLOAT);
    case VARIABLE_ID_DOUBLE:  return(CALCULATION_MODE_DOUBLE);
    case VARIABLE_ID_STRING:  return(CALCULATION_MODE_STRING);
  }
  Serial.printf("Error 4:%s\n", __func__);
  fatal_error(__func__);
}
uint32_t to_calculation_mode(char variable_type){
  switch(variable_type){
    case VARIABLE_TYPE_INT:     return(CALCULATION_MODE_INT);
    case VARIABLE_TYPE_NON:
    case VARIABLE_TYPE_FLOAT:   return(CALCULATION_MODE_FLOAT);
    case VARIABLE_TYPE_DOUBLE:  return(CALCULATION_MODE_DOUBLE);
    case VARIABLE_TYPE_STRING:  return(CALCULATION_MODE_STRING);
  }
  Serial.printf("Error 5:%s\n", __func__);
  fatal_error(__func__);
}

/*
 * プログラム・メモリから変数名を読み出す。
 */
char * read_variable_name(char *variable_name, char *type){
  MEMORY *M = &(memory[current_client_number]);
  char * name = (char *)(M->program_counter);

  variable_name[0]  = name[0];
  *type             = ' ';
  uint32_t count=0;
  for(count=0; is_char_included(CHARACTOR_VARIABLE_2ND, name[count]); count++){
    if(is_char_included(CHARACTOR_VARIABLE_END, name[count])){
      *type = name[count];
      break;
    }
    if(count<(VARIABLE_NAME_MAX_LENGTH)){
      variable_name[count] = name[count];
    }
  }
  variable_name[count <= VARIABLE_NAME_MAX_LENGTH ? count : VARIABLE_NAME_MAX_LENGTH] = '\0';
  M->program_counter += ((count+sizeof(uint32_t)-1) / sizeof(uint32_t));

  return(variable_name);
}
