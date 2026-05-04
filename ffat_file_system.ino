#include "FS.h"
#include "FFat.h"
#include <time.h> 
#include <WiFi.h>
#include "common.h"
#include "debug.h"
#include "error_code.h"

/*
 * Directory
 */
void listDir(fs::FS &fs, const char * dirname, uint8_t levels){
  telnet_service[current_client_number].printf("Listing directory: %s\n", dirname);

  File root = fs.open(dirname);
  if(!root){
    telnet_service[current_client_number].println("Failed to open directory");
    return;
  }
  if(!root.isDirectory()){
    telnet_service[current_client_number].println("Not a directory");
    return;
  }

  File file = root.openNextFile();
  while(file){
    if(file.isDirectory()){
      telnet_service[current_client_number].printf("%-12s     <DIR>  ",file.name());
      time_t t= file.getLastWrite();
      struct tm * tmstruct = localtime(&t);
      telnet_service[current_client_number].printf("%d/%02d/%02d %02d:%02d:%02d\n",(tmstruct->tm_year)+1900,( tmstruct->tm_mon)+1, tmstruct->tm_mday,tmstruct->tm_hour , tmstruct->tm_min, tmstruct->tm_sec);
      if(levels){
        listDir(fs, file.path(), levels -1);
      }
    } else {
      telnet_service[current_client_number].printf("%-12s  ",file.name());
      telnet_service[current_client_number].printf("%8d  ", file.size());
      time_t t= file.getLastWrite();
      struct tm * tmstruct = localtime(&t);
      telnet_service[current_client_number].printf("%d/%02d/%02d %02d:%02d:%02d\n",(tmstruct->tm_year)+1900,( tmstruct->tm_mon)+1, tmstruct->tm_mday,tmstruct->tm_hour , tmstruct->tm_min, tmstruct->tm_sec);
    }
    file = root.openNextFile();
  }
  telnet_service[current_client_number].printf("%d bytes free.\n", FFat.freeBytes());
}
