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

#define STEP_1ST_PARAM  0
#define STEP_OPERATOR   1
#define STEP_2ND_PARAM  2
#define STEP_FUNCTION   3

uint32_t bracket_nesting = 0;
ACCUMULATOR acc[2];
STRING_BUFFER string_buffer[2];

uint32_t operator_priority(uint32_t operator_code);
ACCUMULATOR read_value_from_program(void);
ACCUMULATOR calculate_by_operator(ACCUMULATOR acc_0, ACCUMULATOR acc_1, uint32_t operator_code);
bool is_error_by_space_check(void);
void revert_sign_accumulator(ACCUMULATOR *value_ptr);
void duplicate_accumulator(ACCUMULATOR *acc, uint32_t duplicate_from);

/*
 * 数式を計算する。
 */
void calculate_formula(void){
  MEMORY *M = &(memory[current_client_number]);
  ACCUMULATOR answer;
  uint32_t stage = STEP_1ST_PARAM;
  uint32_t previous_operator = OPERATOR_START;
  uint32_t current_function  = STATEMENT_NO_FUNC;
  uint32_t byte_pos = 0;
  uint32_t stack_start = M->stack_last_pos;
  bool is_negative = false;
  bool is_pull_code_from_stack = false;

  string_buffer[0].length=0;
  string_buffer[1].length=0;

  while(true){
    uint32_t code = *(M->program_counter);      

    #ifdef DEBUG_FLAG // デバッグ用 **************************************************************
    Serial.printf("%d : %08X(A:%08X),%08x,", stage, code, M->program_counter, previous_operator);
    print_accumulator(acc);
    #endif // **********************************************************************************
    char * byte_ptr = (char *)(M->program_counter);
    if(*byte_ptr==' '){
      M->program_counter++;
      continue;
    }
    /*
    // バイト単位のデータの処理を行う
    for(;(byte_pos<sizeof(uint32_t)) && (byte_ptr[byte_pos]==' '); byte_pos++);
    if(byte_pos == sizeof(uint32_t)){
      byte_pos = 0;
      M->program_counter += 1;
      continue;
    }
    else if(byte_pos > 0){
      if(byte_ptr[byte_pos] == '\0'){
        byte_pos = 0;
        M->program_counter += 1;
        continue;
      }
      else if(byte_ptr[byte_pos] == ':'){
        byte_pos++;
        continue;
      }
    }
    */

    // ワード単位のデータの処理
    if((code==PROGRAM_EOL) || ((code & MASK_IDENTIFIER)==IDENTIFIER_SEPARATER)){  // 終了
      if(M->stack_last_pos==stack_start){
        Serial.println(previous_operator, HEX);
        acc[0] = calculate_by_operator(acc[0], acc[1], previous_operator);
        break;
      }
      is_pull_code_from_stack = true;
    }
    if(is_pull_code_from_stack){
      if(M->stack_last_pos!=stack_start){
        pull_value_from_stack(&code);
        #ifdef DEBUG_FLAG // デバッグ用 ***************************************
        Serial.printf("code:%08x, stack:%d\n", code, M->stack_last_pos);
        #endif // ***********************************************************
      }
      else goto ERR1;
    }
    if((stage==STEP_1ST_PARAM) || (stage==STEP_2ND_PARAM)){
      if(*byte_ptr == '"'){                                               // 文字列の場合
        if(M->value_type==VALUE_TYPE_NUMERIC) goto ERR2;
        M->value_type = VALUE_TYPE_STRING;
        uint32_t copy_length;
        copy_basic_string(&(string_buffer[0]), byte_ptr+1, &copy_length);
        for(int32_t i=0; i<string_buffer[0].length; i++)  Serial.print(string_buffer[0].string[i]);
        M->program_counter += (copy_length+2+3)/sizeof(uint32_t);
      }
      else if(code==OPERATOR_PLUS){                                       // 符号＋の場合
        if(M->value_type==VALUE_TYPE_STRING) goto ERR2;
        M->value_type = VALUE_TYPE_NUMERIC;
        is_negative = false;
        M->program_counter += 1;
      }
      else if(code==OPERATOR_MINUS){                                      // 符号ーの場合
        if(M->value_type==VALUE_TYPE_STRING) goto ERR2;
        M->value_type = VALUE_TYPE_NUMERIC;
        is_negative = true;
        M->program_counter += 1;
      }
      else if((code & MASK_IDENTIFIER)==IDENTIFIER_CONSTANT){             // 数値の場合
        if(M->value_type==VALUE_TYPE_STRING) goto ERR2;
        M->value_type = VALUE_TYPE_NUMERIC;
        if(is_pull_code_from_stack){
          acc[1] = pull_acc_from_stack(code);
        }
        else{
          uint32_t previous_calculate_mode = M->calculation_mode;
          acc[0] = read_value_from_program(); if(M->is_break) return;
          if(is_negative) revert_sign_accumulator(&(acc[0]));
          is_negative = false;
          duplicate_accumulator(&(acc[1]), previous_calculate_mode);
        }
        stage = STEP_OPERATOR;
      }
      else if(is_char_included(CHARACTOR_VARIABLE_1ST, *byte_ptr)){       // 変数の場合
        char variable_name[VARIABLE_NAME_MAX_LENGTH];
        char variable_type;
        read_variable_name(variable_name, &variable_type);  // プログラムから変数名を読み出す。
        uint32_t variable_index = register_variable_to_memory(variable_name, variable_type); if(M->is_break) return;
        uint32_t previous_calculate_mode = M->calculation_mode;
        acc[0] = read_from_variable_memory(variable_index); if(M->is_break) return;
        if(is_negative) revert_sign_accumulator(&(acc[0]));
        is_negative = false;
        duplicate_accumulator(&(acc[1]), previous_calculate_mode);
        stage = STEP_OPERATOR;
      }
      else if(((code & MASK_IDENTIFIER) == IDENTIFIER_FUNCTION) || (code==OPERATOR_BRACKET_1)){ // '('または関数の場合
        bracket_nesting++;
        if(stage==STEP_2ND_PARAM){
          push_acc_to_stack(acc[1]);
          push_value_to_stack(IDENTIFIER_CONSTANT + (M->calculation_mode << 8));
          push_value_to_stack(previous_operator);
          if(M->is_break) return;
        }
        push_value_to_stack(code);
        M->program_counter += 1;
        previous_operator = OPERATOR_START;
        stage = code==OPERATOR_BRACKET_1 ? STEP_1ST_PARAM : STEP_FUNCTION;
      }
      else goto ERR0;
    }
    else if(stage==STEP_FUNCTION){
      if(code==OPERATOR_BRACKET_1){ // '（'の場合
        bracket_nesting++;
        M->program_counter += 1;
        previous_operator = OPERATOR_START;
        stage = STEP_1ST_PARAM;
      }
      else goto ERR0;
    }
    else if(stage==STEP_OPERATOR){
      if(code==OPERATOR_BRACKET_2){                                           // '）'の場合
        bracket_nesting--;
        M->program_counter += 1;
        acc[0] = calculate_by_operator(acc[0], acc[1], previous_operator);
        is_pull_code_from_stack = true;
        previous_operator = OPERATOR_START;
        stage = STEP_OPERATOR;
      }
      else if(code==OPERATOR_BRACKET_1){                                      // '（'の場合
        if(M->stack_last_pos!=stack_start){
          pull_value_from_stack(&previous_operator);
          uint32_t value_type;
          pull_value_from_stack(&value_type);
          acc[1] = pull_acc_from_stack(value_type);
        }
        else{
          previous_operator = OPERATOR_START;
        }
        is_pull_code_from_stack = false;
        stage = STEP_OPERATOR;
      }
      else if((code & MASK_IDENTIFIER)==IDENTIFIER_OPERATOR){                 // 演算子の場合
        if(is_pull_code_from_stack){
          acc[0] = calculate_by_operator(acc[0], acc[1], previous_operator);
        }
        else{
          M->program_counter += 1;
          if(previous_operator != OPERATOR_START){                            // 以前の演算子の保存が既にあったら、
            if(operator_priority(code) > operator_priority(previous_operator)){ // かつ、計算する演算子がプライオリティが高かったら、
              push_acc_to_stack(acc[1]);
              push_value_to_stack((uint32_t)IDENTIFIER_CONSTANT + (M->calculation_mode << 8));
              push_value_to_stack(previous_operator);
            }
            else{                                                               // 低かったら、
              acc[0] = calculate_by_operator(acc[0], acc[1], previous_operator); if(M->is_break) return;  // 一つ前の計算を実行する
            }
          }
        }
        acc[1] = acc[0];
        previous_operator = code;
        stage = STEP_2ND_PARAM;
      }
      else if((code & MASK_IDENTIFIER) == IDENTIFIER_FUNCTION){
        acc[0] = calculate_by_operator(acc[0], acc[1], previous_operator);
        acc[0] = calculate_function(code, acc[0]);
        if(M->stack_last_pos!=stack_start){
          pull_value_from_stack(&previous_operator);
          uint32_t value_type;
          pull_value_from_stack(&value_type);
          acc[1] = pull_acc_from_stack(value_type);
          stage = STEP_OPERATOR;
        }
        else{
          previous_operator = OPERATOR_START;
          stage = STEP_OPERATOR;
        }
        is_pull_code_from_stack = false;
      }
      else goto ERR0;
    }
    else goto ERR9;
  }
  return;

ERR0:
  Serial.printf("Error 0:%s\n", __func__);
  M->is_break=true; M->error_code=ERROR_SYNTAX_ERROR; return;
ERR1:
  Serial.printf("Error 1:%s\n", __func__);
  M->is_break=true; M->error_code=ERROR_STACK_UNDERFLOW; return;
ERR2:
  Serial.printf("Error 2:%s\n", __func__);
  M->is_break=true; M->error_code=ERROR_TYPE_MISMATCH; return;
ERR9:
  fatal_error(__func__);
}

/*
 * 関数の計算をする。
 */
ACCUMULATOR calculate_function(uint32_t function, ACCUMULATOR value){
  MEMORY *M = &(memory[current_client_number]);
  ACCUMULATOR answer;
  uint32_t calculated_mode;
  int32_t reg_i;
  float   reg_f;
  double  reg_d;

  switch(M->calculation_mode){
    case CALCULATION_MODE_INT:    reg_i=value.i; reg_f=value.i; reg_d=value.i; break;
    case CALCULATION_MODE_FLOAT:  reg_i=value.f; reg_f=value.f; reg_d=value.f; break;
    case CALCULATION_MODE_DOUBLE: reg_i=value.d; reg_f=value.d; reg_d=value.d; break;
    default: fatal_error(__func__);
  }

  switch(function){
    case STATEMENT_INT:     answer.d = floor(reg_d);    calculated_mode=CALCULATION_MODE_DOUBLE;  break;
    case STATEMENT_SGN:     answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT;     break;
    case STATEMENT_ABS:     answer.d = fabs(reg_d);     calculated_mode=CALCULATION_MODE_DOUBLE;  break;
    case STATEMENT_FIX:     answer.d = ceil(reg_d);     calculated_mode=CALCULATION_MODE_DOUBLE;  break;
    case STATEMENT_RND:     answer.i = rand();          calculated_mode=CALCULATION_MODE_INT;     break;
    case STATEMENT_EXP:     answer.d = exp(reg_d);      calculated_mode=CALCULATION_MODE_DOUBLE;  break;
    case STATEMENT_LOG:     answer.d = log(reg_d);      calculated_mode=CALCULATION_MODE_DOUBLE;  break;
    case STATEMENT_SQR:     answer.d = sqrt(reg_d);     calculated_mode=CALCULATION_MODE_DOUBLE;  break;
    case STATEMENT_SIN:     answer.d = sin(reg_d);      calculated_mode=CALCULATION_MODE_DOUBLE;  break;
    case STATEMENT_COS:     answer.d = cos(reg_d);      calculated_mode=CALCULATION_MODE_DOUBLE;  break;
    case STATEMENT_TAN:     answer.d = tan(reg_d);      calculated_mode=CALCULATION_MODE_DOUBLE;  break;
    case STATEMENT_ASIN:    answer.d = asin(reg_d);     calculated_mode=CALCULATION_MODE_DOUBLE;  break;
    case STATEMENT_ACOS:    answer.d = acos(reg_d);     calculated_mode=CALCULATION_MODE_DOUBLE;  break;
    case STATEMENT_ATAN:    answer.d = atan(reg_d);     calculated_mode=CALCULATION_MODE_DOUBLE;  break;
    case STATEMENT_CSNG:    answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_CDBL:    answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_CINT:    answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_CLONG:   answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_ASC:     answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_CHR4:    answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_LEFT4:   answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_MID4:    answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_RIGHT4:  answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_HEX4:    answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_OCT4:    answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_SPACE4:  answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_INSTR:   answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_LEN:     answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_VAL:     answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_ERR:     answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_ERL:     answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_TIME:    answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_DATE:    answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_SPC:     answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_TAB:     answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_CVI:     answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_CVL:     answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_CVS:     answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_CVD:     answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_MKI4:    answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_MKL4:    answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_MKS4:    answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_MKD4:    answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    case STATEMENT_DSKI4:   answer.i = reg_i;           calculated_mode=CALCULATION_MODE_INT; break;
    default: fatal_error(__func__);
  }

  switch(calculated_mode){
    case CALCULATION_MODE_INT:        //　入力が整数型の場合で、
      switch(M->calculation_mode){ 
        case CALCULATION_MODE_INT:      // 出力が整数型の場合は何もしない。
          break;
        case CALCULATION_MODE_FLOAT:    // 出力が単精度実数型の場合は入力を単精度実数型に変換。
          answer.f = answer.i;
          break;
        case CALCULATION_MODE_DOUBLE:   // 出力が倍精度実数型の場合は入力を倍精度実数型に変換。
          answer.d = answer.i;
          break;
        default:  fatal_error(__func__);

      }
      break;
    case CALCULATION_MODE_FLOAT:      // 入力が単精度実数型の場合で、
      switch(M->calculation_mode){ 
        case CALCULATION_MODE_INT:      // calculation_modeが整数型の場合は出力を単精度実数型にPromoteさせて、break無しで下へ。
          M->calculation_mode = CALCULATION_MODE_FLOAT; 
        case CALCULATION_MODE_FLOAT:    // calculation_modeが整数型、もしくは単精度実数型の場合は何もしない。
          break;
        case CALCULATION_MODE_DOUBLE:   // calculation_modeが倍精度実数型の場合は入力を倍精度実数型に変換。
          answer.d = answer.f;
          break;
        default: fatal_error(__func__);
      }
      break;
    case CALCULATION_MODE_DOUBLE:      // 入力が倍精度実数型の場合で、
      switch(M->calculation_mode){ 
        case CALCULATION_MODE_INT:      // calculation_modeが整数型の場合もしくは。。
        case CALCULATION_MODE_FLOAT:    // calculation_modeが単精度型の場合は出力を倍精度実数型にPromoteさせて、break無しで下へ。
          M->calculation_mode = CALCULATION_MODE_DOUBLE;
        case CALCULATION_MODE_DOUBLE:   // calculation_modeは必ず倍精度になってくるので、何もしない。
          break;
        default: fatal_error(__func__);
      }
      break;
  }

  return(answer);
}
/*
 * 演算子のプライオリティを返す。
 */
uint32_t operator_priority(uint32_t operator_code){
  switch(operator_code){
    case OPERATOR_PLUS:   return(PRIORITY_PLUS);
    case OPERATOR_MINUS:  return(PRIORITY_MINUS);
    case OPERATOR_MUL:    return(PRIORITY_MUL);
    case OPERATOR_DIV:    return(PRIORITY_DIV);
    case OPERATOR_MOD:    return(PRIORITY_MOD);
    case OPERATOR_POW:    return(PRIORITY_POW);
  }

ERR0:
  fatal_error(__func__);
}
/*
 *　プログラム中の数値を読み出す。
 */
ACCUMULATOR read_value_from_program(void){
  MEMORY *M = &(memory[current_client_number]);
  ACCUMULATOR answer;

  switch(*(M->program_counter)){
    case VARIABLE_INT:                // 整数型変数変数を読み出した場合
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    answer.i = *((int32_t *)(M->program_counter+1)); break;
        case CALCULATION_MODE_FLOAT:  answer.f = *((int32_t *)(M->program_counter+1)); break;
        case CALCULATION_MODE_DOUBLE: answer.d = *((int32_t *)(M->program_counter+1)); break;
        default:  fatal_error(__func__);
      }
      M->program_counter += 2;
      break;

    case VARIABLE_FLOAT:              // 単精度実数型変数を読み出した場合
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:
          M->calculation_mode = CALCULATION_MODE_FLOAT; // calculation_modeが整数型の時は単精度実数型にPromoteしてBreakなしで下へ
        case CALCULATION_MODE_FLOAT:
          answer.f = *((float *)(M->program_counter+1));
          break;
        case CALCULATION_MODE_DOUBLE:
          answer.d = *((float *)(M->program_counter+1));
          break;
        default: fatal_error(__func__);
      }
      M->program_counter += 2;
      break;

    case VARIABLE_DOUBLE:             // 倍精度実数型変数を読み出した場合
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:
        case CALCULATION_MODE_FLOAT:
          M->calculation_mode = CALCULATION_MODE_DOUBLE; // calculation_modeが整数型、もしくは単精度実数型の時は倍精度実数型にPromoteしてBreakなしで下へ
        case CALCULATION_MODE_DOUBLE:
          answer.d = *((double *)(M->program_counter+1));
          break;
        default: fatal_error(__func__);
      }
      M->program_counter += 3;
      break;
  }

  return(answer);
}

/*
 * 演算子による計算を行う
 */
ACCUMULATOR calculate_by_operator(ACCUMULATOR acc_0, ACCUMULATOR acc_1, uint32_t operator_code){
  MEMORY *M = &(memory[current_client_number]);
  ACCUMULATOR answer;
  
  switch(operator_code){
    case OPERATOR_START:  return(acc_0);
    case OPERATOR_PLUS:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    answer.i = acc_1.i + acc_0.i; break;
        case CALCULATION_MODE_FLOAT:  answer.f = acc_1.f + acc_0.f; break;
        case CALCULATION_MODE_DOUBLE: answer.d = acc_1.d + acc_0.d; break;
        default: fatal_error(__func__);
      }
      break;
    case OPERATOR_MINUS:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    answer.i = acc_1.i - acc_0.i; break;
        case CALCULATION_MODE_FLOAT:  answer.f = acc_1.f - acc_0.f; break;
        case CALCULATION_MODE_DOUBLE: answer.d = acc_1.d - acc_0.d; break;
        default: fatal_error(__func__);
      }
      break;
    case OPERATOR_MUL:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    answer.i = acc_1.i * acc_0.i; break;
        case CALCULATION_MODE_FLOAT:  answer.f = acc_1.f * acc_0.f; break;
        case CALCULATION_MODE_DOUBLE: answer.d = acc_1.d * acc_0.d; break;
        default: fatal_error(__func__);
      }
      break;
    case OPERATOR_DIV:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    answer.i = acc_1.i / acc_0.i; break;
        case CALCULATION_MODE_FLOAT:  answer.f = acc_1.f / acc_0.f; break;
        case CALCULATION_MODE_DOUBLE: answer.d = acc_1.d / acc_0.d; break;
        default: fatal_error(__func__);
      }
      break;
    case OPERATOR_MOD:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    answer.i = (int32_t)(acc_1.i) % (int32_t)(acc_0.i); break;
        case CALCULATION_MODE_FLOAT:  answer.f = (int32_t)(acc_1.f) % (int32_t)(acc_0.f); break;
        case CALCULATION_MODE_DOUBLE: answer.d = (int32_t)(acc_1.d) % (int32_t)(acc_0.d); break;
        default: fatal_error(__func__);
      }
      break;
    case OPERATOR_POW:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    answer.i = pow(acc_1.i, acc_0.i); break;
        case CALCULATION_MODE_FLOAT:  answer.f = pow(acc_1.f, acc_0.f); break;
        case CALCULATION_MODE_DOUBLE: answer.d = pow(acc_1.d, acc_0.d); break;
        default: fatal_error(__func__);
      }
      break;
  }

  return(answer);
}

/*
 * ステートメント間のスペースをチェック、異常があればtrueを返す。
 */
bool is_error_by_space_check(void){
  MEMORY *M = &(memory[current_client_number]);
  uint32_t count;
  char * pos = (char *)(memory[current_client_number].program_counter);
  for(count=0; pos[count]==' '; count++);
  for(; (count%sizeof(uint32_t))!=0; count++){
    if(pos[count] != '\0')  return(true);
  }
  M->program_counter += count/sizeof(uint32_t);

  return(false);
}

/*
 *
 */
uint32_t get_constant_parameter(void){
  MEMORY *M = &(memory[current_client_number]);

  if(is_error_by_space_check()) goto ERR0;
  return(read_value_from_program().i);

ERR0:
  Serial.printf("Error:%s\n", __func__);
  M->is_break=true; M->error_code=ERROR_SYNTAX_ERROR; return(0);  
}

/*
 * アキュムレータの符号を反転する。
 */
void revert_sign_accumulator(ACCUMULATOR *value_ptr){
  MEMORY *M = &(memory[current_client_number]);

  switch(M->calculation_mode){
    case CALCULATION_MODE_INT:    value_ptr->i = -value_ptr->i; break;
    case CALCULATION_MODE_FLOAT:  value_ptr->f = -value_ptr->f; break;
    case CALCULATION_MODE_DOUBLE: value_ptr->d = -value_ptr->d; break;
    default:  fatal_error(__func__);
  }
}

/*
 * アキュムレータのモードを昇格させる。
 */
void duplicate_accumulator(ACCUMULATOR *acc, uint32_t duplicate_from){
  MEMORY *M = &(memory[current_client_number]);

  switch(duplicate_from){
    case CALCULATION_MODE_INT:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:                     break;
        case CALCULATION_MODE_FLOAT:  acc->f = acc->i; break;
        case CALCULATION_MODE_DOUBLE: acc->d = acc->i; break;
        default:  fatal_error(__func__);
      }
      break;
    case CALCULATION_MODE_FLOAT:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    acc->i = acc->f; break;
        case CALCULATION_MODE_FLOAT:                   break;
        case CALCULATION_MODE_DOUBLE: acc->d = acc->f; break;
        default:  fatal_error(__func__);
      }
      break;
    case CALCULATION_MODE_DOUBLE:
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    acc->i = acc->d; break;
        case CALCULATION_MODE_FLOAT:  acc->f = acc->d; break;
        case CALCULATION_MODE_DOUBLE:                  break;
        default:  fatal_error(__func__);
      }
      break;
    default:  fatal_error(__func__);
  }
}

/*
 * accumulatorをスタックに積む。
 */
void push_acc_to_stack(ACCUMULATOR acc){ 
  MEMORY *M = &(memory[current_client_number]);

  switch(M->calculation_mode){
    case CALCULATION_MODE_INT:
      push_value_to_stack(acc.i);
      break;
    case CALCULATION_MODE_FLOAT:
      push_value_to_stack(acc.f);
      break;
    case CALCULATION_MODE_DOUBLE:
      push_value_to_stack(acc.d);
      break;
    default: fatal_error(__func__);
  }
}

/*
 * スタックからaccumulatorを取り出す。
 */
ACCUMULATOR pull_acc_from_stack(uint32_t code){
  MEMORY *M = &(memory[current_client_number]);
  ACCUMULATOR acc;

  switch(code){
    case VARIABLE_INT:
      int32_t value_i;
      pull_value_from_stack(&value_i);
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    acc.i = value_i; break;
        case CALCULATION_MODE_FLOAT:  acc.f = value_i; break;
        case CALCULATION_MODE_DOUBLE: acc.d = value_i; break;
      }
      break;
    case VARIABLE_FLOAT:
      float value_f;
      pull_value_from_stack(&value_f);
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    acc.i = value_f; break;
        case CALCULATION_MODE_FLOAT:  acc.f = value_f; break;
        case CALCULATION_MODE_DOUBLE: acc.d = value_f; break;
      }
      break;
    case VARIABLE_DOUBLE:
      double value_d;
      pull_value_from_stack(&value_d);
      switch(M->calculation_mode){
        case CALCULATION_MODE_INT:    acc.i = value_d; break;
        case CALCULATION_MODE_FLOAT:  acc.f = value_d; break;
        case CALCULATION_MODE_DOUBLE: acc.d = value_d; break;
      }
      break;
    default: fatal_error(__func__);
  }

  return(acc);
}