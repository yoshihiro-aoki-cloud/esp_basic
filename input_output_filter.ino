#include "FS.h"
#include "FFat.h"
#include <time.h> 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <WiFi.h>
#include "common.h"
#include "error_code.h"
#include "statement_code.h"

uint32_t output_file = OUTPUT_FILE_TERMINAL;
File ffat_file_system;

void file_output_filter(char *line_buffer){
  MEMORY *M = &(memory[current_client_number]);

  switch(output_file){
    case OUTPUT_FILE_TERMINAL:
      telnet_service[current_client_number].print(line_buffer);
      break;

    case OUTPUT_FILE_SERIAL:
      Serial.print(line_buffer);
      break;

    case OUTPUT_FILE_FFAT_SYSTEM:
      if(!ffat_file_system.print(line_buffer)){
        M->is_break=true; M->error_code=ERROR_DEVICE_IO_ERROR;
      }
      break;
    }
}