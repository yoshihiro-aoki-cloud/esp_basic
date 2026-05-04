#include "FS.h"
#include "FFat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <WiFi.h>
#include "common.h"
#include "statement_code.h"
#include "debug.h"
#include "error_code.h"

void command_interpreter(uint32_t command);
void command_list(void);
void command_run(void);
void program_execution(void);
void command_print(void);
void command_input(void);
void command_stop(void);
void command_end(void);
void command_new(void);
void command_files(void);
void command_load(void);
void command_save(void);
void command_file_sub(uint32_t command);
void command_name(void);
void command_cd(void);
void command_debug(void);
STATEMENT * decode_program(uint32_t code);
void get_file_path(char * path, char * return_file_name);

char file_path [MAXIMUM_PATH_NAME_SIZE];
char file_path2[MAXIMUM_PATH_NAME_SIZE];

/*
 * １行分のステートメントを実行する
 */
void execute_1_line(uint32_t * start_memory_ptr){
  MEMORY *M = &(memory[current_client_number]);
  for(M->program_counter=start_memory_ptr; *(M->program_counter)!=PROGRAM_EOL; M->program_counter++){
    #ifdef DEBUG_FLAG // デバッグ用 ************************************************************
    Serial.printf("Execution code : %08X\n", *(memory[current_client_number].program_counter));
    #endif // *********************************************************************************
    uint32_t identifier = *(memory[current_client_number].program_counter) & MASK_IDENTIFIER;
    if(identifier == IDENTIFIER_STATEMENT){
      command_interpreter(*(memory[current_client_number].program_counter)); if(M->is_break) return;
    }
    else if(is_char_included(CHARACTOR_VARIABLE_1ST, identifier)){
      variable_assignment();
    }
    else{
      Serial.printf("Error:%s\n", __func__);
      M->error_code = ERROR_SYNTAX_ERROR;
      M->is_break   = true;
      break;
    }
    if(*(M->program_counter) == PROGRAM_EOL) break;
  }
}

/*
 * コマンド・インタプリタ
 */
void command_interpreter(uint32_t command){
  MEMORY *M = &(memory[current_client_number]);

  switch(command){
    case STATEMENT_LIST:  command_list();   break;
    case STATEMENT_RUN:   command_run();    break;
    case STATEMENT_PRINT: command_print();  break;
    case STATEMENT_INPUT: command_input();  break;
    case STATEMENT_STOP:  command_stop();   break;
    case STATEMENT_END:   command_end();    break;
    case STATEMENT_NEW:   command_new();    break;
    case STATEMENT_FILES: command_files();  break;
    case STATEMENT_LOAD:  command_load();   break;
    case STATEMENT_SAVE:  command_save();   break;
    case STATEMENT_KILL:  command_file_sub(STATEMENT_KILL);   break;
    case STATEMENT_MKDIR: command_file_sub(STATEMENT_MKDIR);  break;
    case STATEMENT_DELDIR:command_file_sub(STATEMENT_DELDIR); break;
    case STATEMENT_NAME:  command_name();   break;
    case STATEMENT_CD:    command_cd();     break;
    case STATEMENT_QUIT:  command_quit();   break;

    #ifdef DEBUG_FLAG
    case DEBUG_ENTORY_1:  command_debug();  break;
    #endif

    default: M->is_break=true; M->error_code=ERROR_SYNTAX_ERROR;  Serial.printf("Error:%s\n", __func__); break;

  }
}

/*
 * LISTコマンドの実行
 */
void command_list(void){
  uint32_t program_size = memory[current_client_number].program_last_pos;
  uint32_t pos = 0;
  for(uint32_t index=0; index<program_size; index++){
    uint32_t * code_ptr = memory[current_client_number].program_memory + index;
    uint32_t code = *code_ptr;
    uint32_t next_line;
    uint32_t line_number;
    char out[PRINTF_BUFFER_FOR_DOUBLE];
    if(pos == 0)  next_line = code;
    else if(pos == 1){
      line_number = code;
      sprintf(out, "%d ", line_number); file_output_filter(out);
    }
    else{
      uint32_t identifier = code & MASK_IDENTIFIER;
      if((identifier == IDENTIFIER_STATEMENT) || (identifier == IDENTIFIER_FUNCTION) || (identifier == IDENTIFIER_OPERATOR) || (identifier == IDENTIFIER_SEPARATER)){
        STATEMENT *statement = decode_program(code);
        if(statement != NULL) file_output_filter(statement->name);
      }
      else if(identifier == IDENTIFIER_CONSTANT){
        if(code == VARIABLE_INT){
          sprintf(out, "%d", *((int32_t *)(code_ptr+1))); file_output_filter(out);
          index += VARIABLE_SIZE_INT;
        }
        else if(code == VARIABLE_FLOAT){  // 単精度実数型の出力
          translate_value_basic_style(out, *((float *)(code_ptr+1))); file_output_filter(out);
          index += VARIABLE_SIZE_FLOAT;
        }
        else if(code == VARIABLE_DOUBLE){ // 倍精度実数型の出力
          translate_value_basic_style(out, *((double *)(code_ptr+1))); file_output_filter(out);
          index += VARIABLE_SIZE_DOUBLE;
        }
        else if(code == VARIABLE_STRING){ // 文字型の出力
          // 多分必要ない
          index += VARIABLE_SIZE_DOUBLE;
        }
      }
      else if(code == 0){
        pos = 0;
        file_output_filter("\n");
        continue;
      }
      else{
        for(uint32_t i=0; i<4; i++){
          char c = ((char *)(code_ptr))[i];
          if(c == '\0') break;
          sprintf(out, "%c", c); file_output_filter(out);
        }
      }
    }
    pos++;
  }
}

/*
 * RUNコマンドの実行
 */
void command_run(void){
  MEMORY *M = &(memory[current_client_number]);
  M->is_run   = true;
  M->is_break = true;
  M->is_input_accept  = false;

  M->variable_last_pos = 0;
  M->stack_last_pos    = 0;
}
void program_execution(void){
  MEMORY *M = &(memory[current_client_number]);

  for(uint32_t index=0; index<M->program_last_pos; index=M->program_memory[index]){
    M->line_number  = M->program_memory[index +1];

    #ifdef DEBUG_FLAG // デバッグ用 *******************
    Serial.printf("Line number:%d\n", M->line_number);
    #endif // ****************************************
    execute_1_line(M->program_memory + index +2); if(M->is_break) break;
  }
}

/*
 * PRINTコマンドの実行
 */
void command_print(void){
  MEMORY *M = &(memory[current_client_number]);
  char buffer[PRINTF_BUFFER_FOR_DOUBLE];

  M->program_counter++;

  uint32_t current_space = 0;
  while(true){
    M->calculation_mode = CALCULATION_MODE_INT;
    calculate_formula(); if(M->is_break) return;

    //telnet_service[current_client_number].printf("calculation mode:%d\n", M->calculation_mode);
    switch(M->calculation_mode){
      case CALCULATION_MODE_INT:
        telnet_service[current_client_number].printf("%s", translate_value_basic_style(buffer, (float)acc[0].i));
        break;
      case CALCULATION_MODE_FLOAT:
        telnet_service[current_client_number].printf("%s", translate_value_basic_style(buffer, (float)acc[0].f));
        break;
      case CALCULATION_MODE_DOUBLE:
        telnet_service[current_client_number].printf("%s", translate_value_basic_style(buffer, (float)acc[0].d));
        break;
    }
    current_space += strlen(buffer);
    if(*(M->program_counter)==SEPARATER_SEMICORON){
      M->program_counter++;
      telnet_service[current_client_number].printf(" ");
      current_space++;
      continue;
    }
    else if(*(M->program_counter)==SEPARATER_CONMA){
      M->program_counter++;
      for(;(current_space%PRINT_SEPARETE_SPACE)!=(PRINT_SEPARETE_SPACE-1); current_space++) telnet_service[current_client_number].printf(" ");
      continue;
    }
    telnet_service[current_client_number].printf("\n");
    break;
  }
}

/*
 * INPUTコマンドの実行
 */
void command_input(void){
  MEMORY *M = &(memory[current_client_number]);
  M->program_counter++;

  char * byte_ptr = (char *)(M->program_counter);
  while(byte_ptr[0]==' '){  // スペースをスキップ
    M->program_counter++;
    byte_ptr = (char *)(M->program_counter);
  }

  M->is_input_accept = true;
  M->is_command_line = false;
  while(M->is_input_accept) delay(10);
  M->is_command_line = true;

  ACCUMULATOR value;
  numeric_translation(&value);

  if(is_char_included(CHARACTOR_VARIABLE_1ST, byte_ptr[0])){
    char variable_name[VARIABLE_NAME_MAX_LENGTH+1];
    char variable_type;

    read_variable_name(variable_name, &variable_type);  // プログラム・メモリから変数名を読み出す。
    uint32_t variable_index = register_variable_to_memory(variable_name, variable_type); if(M->is_break) return;
    write_to_variable_memory(variable_index, value);
  }
}

/*
 * STOPコマンドの実行
 */
void command_stop(void){
  MEMORY *M = &(memory[current_client_number]);
  M->is_break   = true;
  M->error_code = ERROR_BREAK;
}

/*
 * ENDコマンドの実行
 */
void command_end(void){
  MEMORY *M = &(memory[current_client_number]);
  M->is_break   = true;
  M->error_code = ERROR_NO_ERROR;
}

/*
 * NEWコマンドの実行
 */
void command_new(void){
  MEMORY *M = &(memory[current_client_number]);

  M->program_counter++;
  if(*(M->program_counter) != PROGRAM_EOL){
    size_t memory_size = get_constant_parameter(); if(M->is_break) return;
    if((memory_size < MINIMUM_PROGRAM_STEP_SIZE) || (memory_size > MAXIMUM_PROGRAM_STEP_SIZE)) goto ERR0;
    realloc_program_memory(memory_size); if(M->is_break) return;
  }

  M->is_break                             = true;
  M->error_code                           = ERROR_NO_ERROR;
  M->program_last_pos                     = 0;
  M->program_memory[M->program_last_pos]  = PROGRAM_EOL;
  M->variable_last_pos                    = 0;
  M->stack_last_pos                       = 0;

  return;

ERR0:
  M->is_break = true; M->error_code = ERROR_SUBSCRIPT_OUT_OF_RANGE; return;
}

/*
 * FILESコマンドの実行
 */
void command_files(void){
  MEMORY *M = &(memory[current_client_number]);
  listDir(FFat, M->current_directory, 0);
}

/*
 * LOADコマンドの実行
 */
void command_load(void){
  MEMORY *M = &(memory[current_client_number]);

  M->program_counter++;

  get_file_path(file_path, NULL); if(M->is_break) return;
  ffat_file_system = FFat.open(file_path, FILE_READ);
  if(!ffat_file_system){
    M->is_break=true; M->error_code=ERROR_FILE_NOT_FOUND;
    return;
  }

  M->program_last_pos                     = 0;
  M->program_memory[M->program_last_pos]  = PROGRAM_EOL;
  M->variable_last_pos                    = 0;
  M->stack_last_pos                       = 0;

  String command = "";
  while(ffat_file_system.available()){
    char c = ffat_file_system.read();
    if (c == '\n'){
      command_text = command;
      M->is_break   = false;
      M->error_code = ERROR_NO_ERROR;
      line_interpreter(); if(M->is_break) return;
      Serial.println(M->error_code);
      command = "";
    }
    else if(c != '\r'){
      command += c;
    }
  }
  ffat_file_system.close();
  Serial.println(M->error_code);
  M->is_break=true;
}

/*
 * SAVEコマンドの実行
 */
void command_save(void){
  MEMORY *M = &(memory[current_client_number]);

  M->program_counter++;

  get_file_path(file_path, NULL); if(M->is_break) return;
  ffat_file_system = FFat.open(file_path, FILE_WRITE);
  if(!ffat_file_system){
    M->is_break=true; M->error_code=ERROR_FILE_NOT_FOUND;
    return;
  }
  output_file = OUTPUT_FILE_FFAT_SYSTEM;
  command_list();
  ffat_file_system.close();
  output_file = OUTPUT_FILE_TERMINAL;
}

/*
 * KILL/MKDIR/DELDIRコマンドの実行
 */
void command_file_sub(uint32_t command){
  MEMORY *M = &(memory[current_client_number]);

  M->program_counter++;

  get_file_path(file_path, NULL); if(M->is_break) return;
  bool is_error = false;
  switch(command){
    case STATEMENT_KILL:    is_error=!FFat.remove(file_path);  break;
    case STATEMENT_MKDIR:   is_error=!FFat.mkdir(file_path);   break;
    case STATEMENT_DELDIR:  is_error=!FFat.rmdir(file_path);   break;
    default: fatal_error(__func__);
  }
  if(is_error){
    M->is_break=true; M->error_code=ERROR_FILE_NOT_FOUND;
    return;
  }
}

/*
 * NAMEコマンドの実行
 */
void command_name(void){
  MEMORY *M = &(memory[current_client_number]);

  M->program_counter++;

  get_file_path(file_path, NULL); if(M->is_break) return;
  if(*(M->program_counter) != SEPARATER_AS){
    M->is_break=true; M->error_code=ERROR_SYNTAX_ERROR;
    return;
  }
  M->program_counter++;
  get_file_path(file_path2, NULL); if(M->is_break) return;
  if(!FFat.rename(file_path, file_path2)){
    M->is_break=true; M->error_code=ERROR_FILE_NOT_FOUND;
    return;
  }
}

/*
 * CDコマンドの実行
 */
void command_cd(void){
  MEMORY *M = &(memory[current_client_number]);
  char file_name[MAXIMUM_FILE_NAME_SIZE];

  M->program_counter++;

  get_file_path(file_path, file_name); if(M->is_break) return;

  uint32_t last_slash_pos = 0;
  if(strcmp(file_name, "..")==0){
    for(uint32_t pos=0; M->current_directory[pos]!='\0'; pos++){
      if(M->current_directory[pos]=='/')  last_slash_pos=pos;
    }
    if(last_slash_pos==0){
      M->current_directory[1] = '\0';
    }
    else{
      M->current_directory[last_slash_pos] = '\0';
    }
  
    return;
  }

  File file = FFat.open(file_path);
  if(!file){
    M->is_break=true; M->error_code=ERROR_FILE_NOT_FOUND;
    return;
  }
  if(!file.isDirectory()){
    M->is_break=true; M->error_code=ERROR_FILE_IS_NOT_DIRECTORY;
    file.close();
    return;
  }
  sprintf(M->current_directory, "%s", file_path);
  Serial.println(file_path);
  Serial.println(M->current_directory);
  file.close();
}

/*
 * QUITコマンドの実行
 */
void command_quit(void){
  MEMORY *M = &(memory[current_client_number]);
  M->is_break = true;
  M->is_quit  = true;
}

/*
 * ステートメントをデコードする。
 */
STATEMENT * decode_program(uint32_t code){
  for(uint32_t index=0; index<size_of_statement_list; index++){
    if(statement_list[index].code == code){
      return(&statement_list[index]);
    }
  }
  return(NULL);
}

/*
 * ファイル名を読み出し、ファイルパスを作成する。
 */
void get_file_path(char * return_path, char * return_file_name){
  MEMORY *M = &(memory[current_client_number]);
  char file_name[MAXIMUM_FILE_NAME_SIZE];

  calculate_formula(); if(M->is_break) return;
  basic_string_to_string(file_name);

  if(return_path != NULL){
    if(strcmp(M->current_directory, "/")==0){
      sprintf(return_path, "/%s", file_name);
    }
    else{
      sprintf(return_path, "%s/%s", M->current_directory, file_name);
    }
  }
  if(return_file_name != NULL) strcpy(return_file_name, file_name);
}
