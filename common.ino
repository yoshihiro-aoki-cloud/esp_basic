#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include "common.h"
/*
 * 第２引数の文字が第１引数の文字列の中にあるかどうかチェックする
 */
bool is_char_included(char *charactor_group, char charactor){
  uint32_t group_length = strlen(charactor_group);
  for(uint32_t index=0; index<group_length; index++){
    if(charactor_group[index] == charactor) return(true);
  }
  return(false);
}
