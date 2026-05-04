#pragma once

#include <stdint.h>

#define ERROR_NO_ERROR                   0
#define ERROR_SYNTAX_ERROR               1
#define ERROR_OUT_OF_MEMORY              2
#define ERROR_UNDEFINED_LINE_NUMBER      3
#define ERROR_OUT_OF_MEMORY              4
#define ERROR_SUBSCRIPT_OUT_OF_RANGE     5
#define ERROR_STACK_UNDERFLOW            6
#define ERROR_OUT_OF_STING_SPACE         7
#define ERROR_FILE_NOT_FOUND             8
#define ERROR_DEVICE_IO_ERROR            9
#define ERROR_FILE_IS_NOT_DIRECTORY     10
#define ERROR_TYPE_MISMATCH             11
#define ERROR_BREAK                   1000

typedef struct ERROR_LIST{
  uint32_t code;
  char *message;
} ERROR_LIST;

extern ERROR_LIST error_list[];     // エラーコード対エラーメッセージの対応テーブル
extern uint32_t size_of_error_list; // 上記のサイズ

void print_basic_error_message(void);
char * basic_error_code_to_message(void);
void fatal_error(const char * fatal_error_message);

