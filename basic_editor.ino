#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <WiFi.h>
#include "common.h"
#include "error_code.h"
#include "statement_code.h"
#include "debug.h"

STATEMENT statement_list[] = {
  "RUN",        STATEMENT_RUN,
  "LIST",       STATEMENT_LIST,
  "LOAD",       STATEMENT_LOAD,
  "SAVE",       STATEMENT_SAVE,
  "FILES",      STATEMENT_FILES,
  "AUTO",       STATEMENT_AUTO,
  "DELETE",     STATEMENT_DELETE,
  "UNLIST",     STATEMENT_UNLIST,
  "RENUM",      STATEMENT_RENUM,
  "CONT",       STATEMENT_CONT,
  "KILL",       STATEMENT_KILL,
  "NAME",       STATEMENT_NAME,
  "MERGE",      STATEMENT_MERGE,
  "EDIT",       STATEMENT_EDIT,
  "NEW",        STATEMENT_NEW,
  "MKDIR",      STATEMENT_MKDIR,
  "DELDIR",     STATEMENT_DELDIR,
  "CD",         STATEMENT_CD,
  "PRINT",      STATEMENT_PRINT,
  "?",          STATEMENT_PRINT,
  "INPUT",      STATEMENT_INPUT,
  "FOR",        STATEMENT_FOR,
//  "TO",         STATEMENT_TO,
//  "STEP",       STATEMENT_STEP,
  "NEXT",       STATEMENT_NEXT,
  "IF",         STATEMENT_IF,
  "THEN",       STATEMENT_THEN,
  "ELSE",       STATEMENT_ELSE,
  "WHILE",      STATEMENT_WHILE,
  "WEND",       STATEMENT_WEND,
  "STOP",       STATEMENT_STOP,
  "END",        STATEMENT_END,
  "GOTO",       STATEMENT_GOTO,
  "GOSUB",      STATEMENT_GOSUB,
  "RETURN",     STATEMENT_RETURN,
  "DEFINT",     STATEMENT_DEFINT,
  "DEFLONG",    STATEMENT_DEFLONG,
  "DEFSNG",     STATEMENT_DEFSNG,
  "DEFDBL",     STATEMENT_DEFDBL,
  "DEFSTR",     STATEMENT_DEFSTR,
  "DEF",        STATEMENT_DEF,
  "FN",         STATEMENT_FN,
  "REM",        STATEMENT_REM,
  "ON",         STATEMENT_ON,
  "OFF",        STATEMENT_OFF,
  "LET",        STATEMENT_LET,
  "SWAP",       STATEMENT_SWAP,
  "DIM",        STATEMENT_DIM,
  "DATA",       STATEMENT_DATA,
  "READ",       STATEMENT_READ,
  "RESTORE",    STATEMENT_RESTORE,
  "LSET",       STATEMENT_LSET,
  "RSET",       STATEMENT_RSET,
  "RANDOMIZE",  STATEMENT_RANDOMIZE,
  "ERROR",      STATEMENT_ERROR,
  "RESUME",     STATEMENT_RESUME,
  "TRON",       STATEMENT_TRON,
  "TROFF",      STATEMENT_TROFF,
  "CHAIN",      STATEMENT_CHAIN,
  "COMMON",     STATEMENT_COMMON,
  "ERASE",      STATEMENT_ERASE,
  "LINE",       STATEMENT_LINE,
  "USING",      STATEMENT_USING,
  "OPEN",       STATEMENT_OPEN,
  "CLOSE",      STATEMENT_CLOSE,
  "FIELD",      STATEMENT_FIELD,
  "GET",        STATEMENT_GET,
  "PUT",        STATEMENT_PUT,
  "DSKO$",      STATEMENT_DSKO4,
  "COLOR",      STATEMENT_COLOR,
  "INTERVAL",   STATEMENT_INTERVAL,
  "QUIT",       STATEMENT_QUIT,
  "INT",        STATEMENT_INT,
  "SGN",        STATEMENT_SGN,
  "ABS",        STATEMENT_ABS,
  "FIX",        STATEMENT_FIX,
  "RND",        STATEMENT_RND,
  "EXP",        STATEMENT_EXP,
  "SQR",        STATEMENT_SQR,
  "LOG",        STATEMENT_LOG,
  "SIN",        STATEMENT_SIN,
  "COS",        STATEMENT_COS,
  "TAN",        STATEMENT_TAN,
  "ASIN",       STATEMENT_ASIN,
  "ACOS",       STATEMENT_ACOS,
  "ATAN",       STATEMENT_ATAN,
  "CSNG",       STATEMENT_CSNG,
  "CDBL",       STATEMENT_CDBL,
  "CINT",       STATEMENT_CINT,
  "CLONG",      STATEMENT_CLONG,
  "ASC",        STATEMENT_ASC,
  "CHR$",       STATEMENT_CHR4,
  "LEFT$",      STATEMENT_LEFT4,
  "MID$",       STATEMENT_MID4,
  "RIGHT$",     STATEMENT_RIGHT4,
  "HEX$",       STATEMENT_HEX4,
  "OCT$",       STATEMENT_OCT4,
  "SPACE$",     STATEMENT_SPACE4,
  "INSTR",      STATEMENT_INSTR,
  "LEN",        STATEMENT_LEN,
  "VAL",        STATEMENT_VAL,
  "ERR",        STATEMENT_ERR,
  "ERL",        STATEMENT_ERL,
  "TIME",       STATEMENT_TIME,
  "DATE",       STATEMENT_DATE,
  "SPC",        STATEMENT_SPC,
  "TAB",        STATEMENT_TAB,
  "CVI",        STATEMENT_CVI,
  "CVL",        STATEMENT_CVL,
  "CVS",        STATEMENT_CVS,
  "CVD",        STATEMENT_CVD,
  "MKI$",       STATEMENT_MKI4,
  "MKL$",       STATEMENT_MKL4,
  "MKS$",       STATEMENT_MKS4,
  "MKD$",       STATEMENT_MKD4,
  "DSKI$",      STATEMENT_DSKI4,
  "=",          OPERATOR_EQUAL,
  "+",          OPERATOR_PLUS,
  "-",          OPERATOR_MINUS,
  "*",          OPERATOR_MUL,
  "/",          OPERATOR_DIV,
  "MOD",        OPERATOR_MOD,
  "^",          OPERATOR_POW,
  "AND",        OPERATOR_AND,
  "OR",         OPERATOR_OR,
  "NOT",        OPERATOR_NOT,
  "XOR",        OPERATOR_XOR,
  "XNOR",       OPERATOR_XNOR,
  "(",          OPERATOR_BRACKET_1,
  ")",          OPERATOR_BRACKET_2,
  ",",          SEPARATER_CONMA,
  ";",          SEPARATER_SEMICORON,
  ":",          SEPARATER_CORON,
  "TO",         SEPARATER_TO,
  "STEP",       SEPARATER_STEP,
  "AS",         SEPARATER_AS,
  "DEBUG",      DEBUG_ENTORY_1
};
uint32_t size_of_statement_list = sizeof(statement_list)/sizeof(STATEMENT);

uint32_t instruction_queue[MAXIMUM_INSTRUCTION_QUEUE];
uint32_t instruction_queue_last_pointer = 0;
String command_text;

uint32_t command_translation(void);
void numeric_translation(ACCUMULATOR *value);
void multi_translation(char *charactor_group, bool is_include, bool is_case_to_upper);
void quatation_translation(void);

/*
 * コマンド入力の処理
 */
void line_interpreter(void){
  MEMORY *M = &(memory[current_client_number]);
  uint32_t error_code = 0;
  
  command_text.trim();

  //　行番号の処理及びダイレクトステートメントのチェック
  uint32_t line_number_figure;
  uint32_t line_number;;
  instruction_queue_last_pointer = 0;
  for(line_number_figure=0; line_number_figure<(command_text.length()) && isdigit(command_text.charAt(line_number_figure)); line_number_figure++);
  if(line_number_figure == 0){
    M->is_direct_statement = true;
    command_text.trim();
    if(command_text.length()==0) return;
  }
  else{
    M->is_direct_statement = false;
    if(instruction_queue_last_pointer<MAXIMUM_INSTRUCTION_QUEUE) instruction_queue[instruction_queue_last_pointer++] = command_text.toInt();
    if(command_text.charAt(line_number_figure) == ' ') line_number_figure++;
    command_text.remove(0, line_number_figure);
  }

  // ステートメントの処理
  while(command_text.length() > 0){
    if(command_text.charAt(0) == '"'){  // ダブル・クォテーションの処理
      quatation_translation();
    }
    else if(is_char_included(CHARACTOR_NUMERIC, command_text.charAt(0))){ // 数値の処理
      numeric_translation(NULL);
    }
    else if(is_char_included(CHARACTOR_INITIAL, command_text.charAt(0))){ // コマンドや変数の処理
      if(command_translation() == STATEMENT_NOTHING)  multi_translation(CHARACTOR_VARIABLE, true, true);
    }
    else{ // その他、特殊文字などの処理
      char string_buffer[sizeof(uint32_t)] = {'\0', '\0', '\0', '\0'};
      for(uint32_t count=0; count<sizeof(uint32_t); count++){ //　最大４文字を１ステップで示す
        if((count==0) || (is_char_included(" ,", command_text.charAt(0)))){
          string_buffer[count] = command_text.charAt(0);
          command_text.remove(0, 1);
          if(command_text.length() == 0) break;
        }
        else break;
      }
      if(instruction_queue_last_pointer<MAXIMUM_INSTRUCTION_QUEUE){
        instruction_queue[instruction_queue_last_pointer++] = *((uint32_t *)string_buffer);
      }
    }
  }
  // instruction queueの最後をEOLにする。  
  if(instruction_queue_last_pointer<MAXIMUM_INSTRUCTION_QUEUE){
    instruction_queue[instruction_queue_last_pointer++] = PROGRAM_EOL;
  }
  else{
    instruction_queue[instruction_queue_last_pointer-1] = PROGRAM_EOL;
  }

  #ifdef DEBUG_FLAG // デバッグ用 *****************************************************
  dump_memory("Insuruction queue", instruction_queue, instruction_queue_last_pointer);
  #endif

  if(M->is_direct_statement){
    execute_1_line(instruction_queue);
    M->is_prompt_request = true;
  }
  else{
    program_to_memory();
    M->is_prompt_request = false;
  }
  M->is_input_accept  = true;
}

/*
 * ダイレクト・ステートメント・メモリ・エリアからプログラム・メモリ・エリアへコピーする。
 */
void program_to_memory(void){
  MEMORY *M = &(memory[current_client_number]);
  uint32_t *  program_memory      = M->program_memory;
  uint32_t    insert_size         = instruction_queue_last_pointer + 1;
  uint32_t    queue_line_number   = instruction_queue[0];
  uint32_t    memory_insert_pos   = search_line_number(queue_line_number);  // queueのライン番号より大きいラインを探す
  uint32_t    memory_last_pos     = M->program_last_pos;
  uint32_t    memory_next_pos     = program_memory[memory_insert_pos];
  uint32_t    memory_line_number  = (memory_insert_pos!=memory_last_pos) ? program_memory[memory_insert_pos+1] : 0;
  int16_t     shift_direction;
  uint16_t    shift_size;

  // プログラム移動のための準備を行う。
  if(instruction_queue_last_pointer == 2){
    insert_size = 0;
    if((memory_insert_pos==memory_last_pos) || (queue_line_number!=memory_line_number)) goto ERR0;
  }
  if(memory_insert_pos==memory_last_pos){
    shift_direction = 0;
    shift_size      = 0;
    M->program_last_pos += insert_size;
  }
  else if(queue_line_number == memory_line_number){
    uint32_t target_size = memory_next_pos-memory_insert_pos;
    if(program_memory[memory_next_pos] == PROGRAM_EOL){ // 最終行を変更する場合。
      shift_direction = 0;
      shift_size      = 0;
      M->program_last_pos += (insert_size - target_size);  // メモリサイズを調整
    }
    else if(target_size > insert_size){ // 途中行を削除する場合でメモリサイズが減る場合。
      shift_direction = (-1);
      shift_size      = target_size - insert_size;
      // メモリサイズの調整は後で行う
    }
    else if(target_size < insert_size){ // 途中行を削除する場合でメモリサイズが増える場合。
      shift_direction = 1;
      shift_size      = insert_size - target_size;
      // メモリサイズの調整は後で行う
    }
    else{                               // 途中行を削除する場合でメモリサイズが変わらない場合、基本何もしない。
      shift_direction = 0;
      shift_size      = 0;
      // サイズが一緒なのでメモリサイズを調整は無し
    }
  }
  else{
    shift_direction = 1;
    shift_size      = insert_size;
    // メモリサイズの調整は後で行う
  }

  // メモリサイズ・オーバーならエラー
  if((shift_direction > 0) && ((M->program_last_pos+shift_size) >= M->program_size)) goto ERR1;

  // 追加プログラム挿入のため現在のプログラムを移動する。
  if(shift_direction > 0){  //　メモリサイズが増える場合。
    uint32_t index_saved;
    for(uint32_t index=memory_insert_pos; index!=PROGRAM_EOL; index=index_saved){
      index_saved = program_memory[index];  // 次の行へのポインタを一旦保存する。
      program_memory[index] += shift_size;  // 次の行へのポインタを増やす。
    }
    for(uint32_t address=memory_last_pos; address>=memory_insert_pos; address--){
      Serial.printf("%d : %d\n", address, program_memory[address]);
      program_memory[address+shift_size] = program_memory[address]; // 挿入ポイントより先にあるメモリを高アドレスへ移動
    }
    M->program_last_pos += shift_size; // メモリサイズを増やす。
  }
  if(shift_direction < 0){  //　メモリサイズが減る場合。
    uint32_t index_saved;
    for(uint32_t index=memory_next_pos; index!=PROGRAM_EOL; index=program_memory[index_saved]){
      index_saved = program_memory[index];  // 次の行へのポインタを一旦保存する。
      program_memory[index] -= shift_size;  // 次の行へのポインタを減らす。
    }
    for(uint32_t address=memory_next_pos; address<=memory_last_pos; address++){
      program_memory[address-shift_size] = program_memory[address]; // 挿入ポイントより先にあるメモリを低アドレスへ移動
    }
    M->program_last_pos -= shift_size; // メモリサイズを減らす。
  }                   // メモリサイズが変わらない場合は何もしない

  // Queueのプログラムをメモリにコピーする。
  if(insert_size!=0){
    program_memory[memory_insert_pos] = memory_insert_pos + instruction_queue_last_pointer + 1;
    for(uint32_t index=0; index<instruction_queue_last_pointer; index++){
      program_memory[memory_insert_pos+index+1] = instruction_queue[index];
    }
  }
  program_memory[M->program_last_pos] = PROGRAM_EOL;

  return;

ERR0:
  M->is_break=true; M->error_code=ERROR_UNDEFINED_LINE_NUMBER; return;
ERR1:
  M->is_break=true; M->error_code=ERROR_OUT_OF_MEMORY;         return;
}

/*
 * プログラムメモリの中の指定した行番号を検索する。無い場合には最も近い大きい番号
 */
uint32_t search_line_number(uint32_t line_number){
  uint32_t * program_memory = memory[current_client_number].program_memory;
  uint32_t address;
  for(address=0; program_memory[address]!=PROGRAM_EOL; address=program_memory[address]){
    if(program_memory[address+1] >= line_number) break;
  }

  return(address);
}

/*
 * コマンドのエンコードを行う
 */
uint32_t command_translation(void){
  for(uint32_t index=0; index<sizeof(statement_list)/sizeof(STATEMENT); index++){
    String temp = command_text;
    temp.toUpperCase();
    if(temp.startsWith(statement_list[index].name)){
      command_text.remove(0, strlen(statement_list[index].name));
      if(instruction_queue_last_pointer<MAXIMUM_INSTRUCTION_QUEUE) instruction_queue[instruction_queue_last_pointer++] = statement_list[index].code;
      return(statement_list[index].code);
    }
  }

  return(STATEMENT_NOTHING);
}

/*
 * 数値のエンコードを行う
 */
void numeric_translation(ACCUMULATOR *value){
  MEMORY *M = &(memory[current_client_number]);

  uint32_t index;
  bool is_float = false;
  bool is_double = false;
  for(index=0; index<(command_text.length()); index++){ // 数値の型を調べる
    if(command_text.charAt(index) == '.'){      // ピリオドを含んでいれば取り敢えず単精度実数型に設定
      if(is_float)  break;
      is_float  = true;
      continue;
    }
    else if(command_text.charAt(index) == '%'){ // ％で終われば強制的に整数型
      is_float  = false;
      is_double = false;
      index++;
      break;
    }
    else if(command_text.charAt(index) == '!'){ // ！で終われば強制的に単精度実数型
      is_float  = true;
      is_double = false;
      index++;
      break;
    }
    else if(command_text.charAt(index) == '#'){ // ＃で終われば強制的に倍精度実数型
      is_float  = true;
      is_double = true;
      index++;
      break;
    }
    if(!is_char_included(CHARACTOR_NUMERIC, command_text.charAt(index)))  break;
  }
  if(is_float){ // 実数型の処理
    if(is_double){ // 倍精度用
      if(value!=NULL){
        value->d = command_text.toDouble();
        M->calculation_mode = CALCULATION_MODE_DOUBLE;
      }
      else{
        if((instruction_queue_last_pointer+2) < MAXIMUM_INSTRUCTION_QUEUE){
          instruction_queue[instruction_queue_last_pointer++] = VARIABLE_DOUBLE;
          *((double *)(&instruction_queue[instruction_queue_last_pointer])) = command_text.toDouble();
          instruction_queue_last_pointer += VARIABLE_SIZE_DOUBLE;
        }
      }
    }
    else{       // 単精度用
      if(value!=NULL){
        value->f = command_text.toDouble();
        M->calculation_mode = CALCULATION_MODE_FLOAT;
      }
      else{
        if((instruction_queue_last_pointer+1) < MAXIMUM_INSTRUCTION_QUEUE){
          instruction_queue[instruction_queue_last_pointer++] = VARIABLE_FLOAT;
          *((float *)(&instruction_queue[instruction_queue_last_pointer])) = command_text.toFloat();
          instruction_queue_last_pointer += VARIABLE_SIZE_FLOAT;
        }
      }
    }
  }
  else{       // 整数型の処理
    if(value!=NULL){
      value->i = command_text.toDouble();
      M->calculation_mode = CALCULATION_MODE_INT;
    }
    else{
      if((instruction_queue_last_pointer+1) < MAXIMUM_INSTRUCTION_QUEUE){
        instruction_queue[instruction_queue_last_pointer++] = VARIABLE_INT;
        instruction_queue[instruction_queue_last_pointer++] = command_text.toInt();
      }
    }
  }
  command_text.remove(0, index);
}

/*
 * ダブル・クォテーションで包まれた文字列の処理
 */
void quatation_translation(void){
  char string_buffer[sizeof(uint32_t)];
  uint32_t index, pos;
  string_buffer[0] = command_text.charAt(0);
  for(index=1, pos=1; index<command_text.length(); index++){
    string_buffer[pos++] = command_text.charAt(index);
    if(pos == sizeof(uint32_t)){
      if(instruction_queue_last_pointer<MAXIMUM_INSTRUCTION_QUEUE){
          instruction_queue[instruction_queue_last_pointer++] = *((uint32_t *)string_buffer);
      }
      pos = 0;
    }
    if(command_text.charAt(index) == '"'){
      index++;
      break;
    }
  }
  command_text.remove(0, index);
  if(pos != 0){
    for(; pos < sizeof(uint32_t); pos++){
      string_buffer[pos] = '\0';
    }
    if(instruction_queue_last_pointer<MAXIMUM_INSTRUCTION_QUEUE){
      instruction_queue[instruction_queue_last_pointer++] = *((uint32_t *)string_buffer);
    }
  }
}

/*
 * 各種エンコードを行う
 */
void multi_translation(char *charactor_group, bool is_include, bool is_case_to_upper){
  char string_buffer[sizeof(uint32_t)];
  uint32_t index, pos;
  for(index=0, pos=0; index<command_text.length(); index++){
    char command_text_top = command_text.charAt(index);
    if( ( is_include &&  is_char_included(charactor_group, command_text_top))
    ||  (!is_include && !is_char_included(charactor_group, command_text_top))   ){
      string_buffer[pos++] = is_case_to_upper ? toupper(command_text_top) : command_text_top;
      if((pos == sizeof(uint32_t)) || (is_char_included(CHARACTOR_VARIABLE_END, command_text_top))){
        for(; pos < sizeof(uint32_t); pos++)  string_buffer[pos] = '\0';  // 余ったstring_bufferのエリアを0で埋める
        if(instruction_queue_last_pointer<MAXIMUM_INSTRUCTION_QUEUE){
          instruction_queue[instruction_queue_last_pointer++] = *((uint32_t *)string_buffer);
        }
        pos = 0;
      }
    }
    else  break;
  }
  command_text.remove(0, index);
  if(pos != 0){
    for(; pos < sizeof(uint32_t); pos++)  string_buffer[pos] = '\0';
    if(instruction_queue_last_pointer<MAXIMUM_INSTRUCTION_QUEUE){
      instruction_queue[instruction_queue_last_pointer++] = *((uint32_t *)string_buffer);
    }
  }
}
