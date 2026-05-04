#pragma once

#include <stdio.h>
#include <stdint.h>

#define VERSION_NUMBER              "0.2"

#define MAXIMUM_TELNET_CONNECTION         4
#define MAXIMUM_INSTRUCTION_QUEUE       256
#define DEFAULT_PROGRAM_STEP_SIZE     65536
#define DEFAULT_VARIABLE_SIZE         65536
#define DEFAULT_STACK_SIZE             1024
#define DEFAULT_STRING_BYTE_SIZE      65536

#define MINIMUM_PROGRAM_STEP_SIZE      1024
#define MAXIMUM_PROGRAM_STEP_SIZE    262144

#define VARIABLE_NAME_MAX_LENGTH  7
#define VARIABLE_NAME_UINT32_SIZE ((VARIABLE_NAME_MAX_LENGTH + 4) / sizeof(uint32_t))
#define VARIABLE_ID_FIELD_POS     0
#define VARIABLE_NAME_FIELD_POS   1

#define PRINTF_BUFFER_FOR_FLOAT   10
#define PRINTF_BUFFER_FOR_DOUBLE  36

#define VARIABLE_NAME_NOT_FOUND   0xFFFFFFFF

#define PRINT_SEPARETE_SPACE      14

#define CALCULATION_MODE_INT      1
#define CALCULATION_MODE_FLOAT    2
#define CALCULATION_MODE_DOUBLE   3
#define CALCULATION_MODE_STRING   4

#define VALUE_TYPE_NON            0
#define VALUE_TYPE_NUMERIC        1
#define VALUE_TYPE_STRING         2

#define VARIABLE_ID_INT     (0x80 + CALCULATION_MODE_INT)
#define VARIABLE_ID_FLOAT   (0x80 + CALCULATION_MODE_FLOAT)
#define VARIABLE_ID_DOUBLE  (0x80 + CALCULATION_MODE_DOUBLE)
#define VARIABLE_ID_STRING  (0x80 + CALCULATION_MODE_STRING)

#define VARIABLE_STRING_POS       0
#define VARIABLE_STRING_LENGTH    1
#define BASIC_STRING_MAX_LENGTH   255

#define OUTPUT_FILE_TERMINAL      1
#define OUTPUT_FILE_SERIAL        2
#define OUTPUT_FILE_FFAT_SYSTEM   3
#define MAXIMUM_FILE_NAME_SIZE    20
#define MAXIMUM_DIR_NAME_SIZE     256
#define MAXIMUM_PATH_NAME_SIZE    276

typedef struct STATEMENT{
  char *name;
  uint32_t code;
} STATEMENT;

typedef struct MEMORY{
  // メモリ
  uint32_t    program_size;
  uint32_t    program_last_pos;
  uint32_t *  program_memory;
  uint32_t    variable_size;
  uint32_t    variable_last_pos;
  uint32_t *  variable_memory;
  uint32_t    stack_size;
  uint32_t    stack_last_pos;
  uint32_t *  stack_memory;
  uint32_t    string_size;
  char     *  string_memory;
  uint32_t    string_last_pos;

  // レジスタ
  uint32_t *  program_counter;
  uint32_t    line_number;
  uint32_t    error_code;
  uint32_t    calculation_mode;
  uint32_t    value_type;

  // フラグ
  volatile bool is_run;
  volatile bool is_break;
  volatile bool is_quit;
  volatile bool is_direct_statement;
  volatile bool is_prompt_request;
  volatile bool is_input_accept;
  volatile bool is_command_line;

  char        current_directory[MAXIMUM_DIR_NAME_SIZE];
} MEMORY;

typedef union ACCUMULATOR{
  int32_t i;
  float f;
  double d;
  int32_t s[2];
} ACCUMULATOR;

typedef struct BASIC_STRING{
  unsigned ptr :24;
  unsigned length : 8;
} BASIC_STRING;

typedef struct STRING_BUFFER{
  uint8_t length;
  char string[BASIC_STRING_MAX_LENGTH];
} STRING_BUFFER;

extern STATEMENT statement_list[];                            // Statementのコード表
extern uint32_t size_of_statement_list;                       // Statementのコード表のサイズ
extern MEMORY memory[];                                       // プログラム用メモリ
extern uint32_t instruction_queue[MAXIMUM_INSTRUCTION_QUEUE]; // <Global>プログラム入力／ダイレクトステートメント用バッファメモリ
extern uint32_t instruction_queue_last_pointer;               // <Global>プログラム入力／ダイレクトステートメント用バッファの最後を示すポインタ
extern uint16_t current_client_number;                        // <Global>現在選択中のTELNETクライアント番号
extern String command_text;                                   // １行入力用のテキストバッファ
extern uint32_t output_file;
extern ACCUMULATOR acc[2];
extern STRING_BUFFER string_buffer[2];
extern File ffat_file_system;
extern char file_path[MAXIMUM_PATH_NAME_SIZE];

// common.h
bool is_char_included(char *charactor_group, char charactor);
// basic_editor.c
void line_interpreter(void);
void dump_memory(char * message, uint32_t * program_memory, uint32_t memory_size);
void dump_variable(char * message);
// memory_allocation.c
uint32_t allocate_basic_memory(size_t program_size, size_t variable_size, size_t stack_size, size_t string_size);
void free_basic_memory(void);
void push_value_to_stack(uint32_t value); // オーバーロードの符号無し整数型パート
void push_value_to_stack(int32_t value);  // オーバーロードの符号有り整数型パート
void push_value_to_stack(float value);    // オーバーロードの単精度実数型のパート
void push_value_to_stack(double value);   // オーバーロードの倍精度実数型パート
void pull_value_from_stack(uint32_t * value); // オーバーロードの符号無し整数型パート
void pull_value_from_stack(int32_t * value);  // オーバーロードの符号有り整数型パート
void pull_value_from_stack(float * value);    // オーバーロードの単精度実数型のパート
void pull_value_from_stack(double * value);   // オーバーロードの倍精度実数型パート
void realloc_program_memory(size_t new_memory_size);
void print_memory_size(void);
// command_interpreter.c
void execute_1_line(uint32_t * start_memory_ptr);
void program_execution(void);
char * translate_value_basic_style(char *out, float value);
char * translate_value_basic_style(char *out, double value);
// calculation.ino
void calculate_formula(void);
// variable_process.c
void write_to_variable_memory(uint32_t variable_index, ACCUMULATOR value);
ACCUMULATOR read_from_variable_memory(uint32_t variable_index);
uint32_t register_variable_to_memory(char *variable_name, char variable_type);
uint32_t search_variable_from_memory(char *variable_name, char variable_type);
void variable_assignment(void);
void promote_calculation_mode_by_variable_id(uint32_t variable_id);
char * read_variable_name(char *variable_name, char *type);
// print_subroutine.c
uint32_t register_variable_to_memory(char *variable_name, char variable_type);
uint32_t search_variable_from_memory(char *variable_name, char variable_type);

void copy_basic_string(STRING_BUFFER *buffer, char *string, uint32_t *copy_length);
char * basic_string_to_string(char * string);

void file_output_filter(char *line_buffer);
