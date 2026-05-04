#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include "common.h"

#define F_FLOAT_RANGE_L   1E-1
#define F_FLOAT_RANGE_U   1E6
#define F_DOUBLE_RANGE_L  1E-1
#define F_DOUBLE_RANGE_U  1E15

char * remove_space_and_zero(char * buffer, char * last_zero_pos);

/*
 * 数値をBASICスタイルの文字列に変換する
 */
char * translate_value_basic_style(char *out, float value){   // 単精度実数型変数
  char buffer[PRINTF_BUFFER_FOR_DOUBLE];
  char * pos;

  if(((value>F_FLOAT_RANGE_L) && (value<F_FLOAT_RANGE_U)) || (value==0)){
    sprintf(buffer, "%f", value);
    pos = remove_space_and_zero(buffer, buffer+strlen(buffer)-1);
    sprintf(out, "%s", pos);
  }
  else{
    sprintf(buffer, "%e", value);
    char * e_pos = strstr(buffer, "e");
    *e_pos = '\0';
    pos = remove_space_and_zero(buffer, e_pos-1);
    sprintf(out, "%se%s", buffer, e_pos+1);
  }

  return(out);
}
char * translate_value_basic_style(char *out, double value){  // 倍精度実数型変数
  char buffer[PRINTF_BUFFER_FOR_DOUBLE];
  char * pos;

  if(((value>F_DOUBLE_RANGE_L) && (value<F_DOUBLE_RANGE_U)) && (value==0)){
    sprintf(buffer, "%34.16f", value);
    pos = remove_space_and_zero(buffer, buffer+strlen(buffer)-1);
    sprintf(out, "%s#", pos);
  }
  else{
    sprintf(buffer, "%18.16e", value);
    char * e_pos = strstr(buffer, "e");
    *e_pos = '\0';
    pos = remove_space_and_zero(buffer, e_pos-1);
    sprintf(out, "%se%s#", buffer, e_pos+1);
  }


  return(out);
}

/*
 * 文字列の先頭にあるスペースと終わりにある0を削除する
 * 戻り値としてスペースを消した後のbufferポインタを返す
 */
char * remove_space_and_zero(char * buffer, char * last_zero_pos){
  char * pos;

  for(pos=last_zero_pos; *pos=='0'; pos--)  *pos='\0';            // 小数点末尾の０を消す
  if(*pos=='.') *pos='\0';                                        // 小数点が必要なければ消す
  for(pos=buffer; isspace(*pos); pos++);                          // 先頭のスペースを消す

  return(pos);
}