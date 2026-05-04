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
#include "personal.h"

#define LED_BUILTIN           18

#define SERVER_SOCKET_NUMBER  23

const char* ssid     = PERSONAL_INFORMATION_SSID;
const char* password = PERSONAL_INFORMATION_PASSWORD;
const IPAddress ip(192,168,17,50);
const IPAddress gateway(192,168,17,1);
const IPAddress subnet(255,255,255,0);
const IPAddress dns(192,168,17,1);

WiFiServer telnet_server(SERVER_SOCKET_NUMBER, MAXIMUM_TELNET_CONNECTION+1);
WiFiClient telnet_service[MAXIMUM_TELNET_CONNECTION];

TaskHandle_t taskHandle[MAXIMUM_TELNET_CONNECTION];
uint16_t current_client_number = 0; // <Global>現在選択中のTELNETクライアント番号

/*
 * セットアップ
 */
void setup(){
  Serial.begin(115200);
  while(!Serial);

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  if(!WiFi.config(ip, gateway, subnet, dns)){
    Serial.println("Failed at IP address configuration.");
    while(true);
  }

  WiFi.begin(ssid, password);
  Serial.print("Connecting now.");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");

  Serial.println("WiFi connected.");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  configTime(9 * 3600L, 0, "ntp.nict.jp", "time.google.com", "ntp.jst.mfeed.ad.jp");
  struct tm timeInfo;
  getLocalTime(&timeInfo);
  Serial.print(asctime(&timeInfo));

  if(!FFat.begin(true)){
      Serial.println("FFat Mount Failed");
      while(true);
  }

  telnet_server.begin();

  digitalWrite(LED_BUILTIN, HIGH);
}

/*
 * ループ
 */
void loop() {
  WiFiClient telnet_client = telnet_server.available(); // アクセス要求を確認

  if (telnet_client){                                   // アクセスがあったら
    Serial.println("Connection requested.");
    delay(300);
    boolean isConnectionAccepted  = false;
    boolean isMemoryNotAllocated  = false;
    for(uint16_t client_number=0; client_number<MAXIMUM_TELNET_CONNECTION; client_number++){
      if(!telnet_service[client_number]){               // クライアントが接続されていないオブジェクトかチェック
        current_client_number = client_number;          // 現在のところTELNETクライアントに設定
        if (telnet_client.available()){
          while(telnet_client.read() >= 0);             // 受信バッファを空にする
        }
        if(allocate_basic_memory(DEFAULT_PROGRAM_STEP_SIZE, DEFAULT_VARIABLE_SIZE, DEFAULT_STACK_SIZE, DEFAULT_STRING_BYTE_SIZE)){
          isMemoryNotAllocated = true;
          break;    
        }
        telnet_service[client_number] = telnet_client;  // アクセスを受付
        isConnectionAccepted = true;

        send_starting_message();
        print_memory_size();
        MEMORY *M = &(memory[current_client_number]);
        sprintf(M->current_directory, "/");
        M->is_prompt_request  = true;
        M->is_input_accept    = true;
        M->is_command_line    = true;
        Serial.println("Connected.");
        break;
      }
    }
    if(!isConnectionAccepted){                          // 最大アクセス数を超えた場合は切断
      if(isMemoryNotAllocated){
        telnet_client.println("Memory allocation fail!!");
      }
      else{
        telnet_client.println("Maximum number of connection is exceeded!!");
      }
      telnet_client.println("Bye...");
      telnet_client.stop();
      Serial.println("Connection refused.");      
    }
  }

  for(uint16_t client_number=0; client_number<MAXIMUM_TELNET_CONNECTION; client_number++){
    if(telnet_service[client_number].connected()){    // 接続されていたら
      current_client_number = client_number;
      MEMORY *M = &(memory[current_client_number]);
      char task_name[32];
      sprintf(task_name, "T%d", current_client_number);
      if((M->is_prompt_request) && (!M->is_run)) send_ready_prompt();   // リクエストがあったらプロンプトを表示
      if(telnet_service[client_number].available()){  // 受信データがあったら
        String command = "";
        while(M->is_input_accept){                                      // データを受信
          char c = telnet_service[client_number].read();
          if (c == '\n'){
            command_text = command;

            // １ライン実行
            M->is_break         = false;
            M->is_input_accept  = false;
            M->error_code       = ERROR_NO_ERROR;  
            //line_interpreter();
            if(M->is_command_line){
              xTaskCreatePinnedToCore(line_interpreter_new_task, task_name, 4096, NULL, 10, &taskHandle[0], APP_CPU_NUM);
            }
            else{
              M->is_input_accept = false;
            }
            if(M->is_quit){
              quit_and_logoff();
              break;
            }
            if(M->is_run){
              M->is_run               = false;
              M->is_break             = false;
              M->is_direct_statement  = false;
              M->is_prompt_request    = false;
              //program_execution();
              xTaskCreatePinnedToCore(program_execution_new_task, task_name, 4096, NULL, 10, &taskHandle[0], APP_CPU_NUM);
            }
            if(M->error_code!=ERROR_NO_ERROR) print_basic_error_message();
            break;
          }
          else if(c != '\r'){
            command += c;
          }
        }
      }
    }
  }
}

void line_interpreter_new_task(void *args){
  line_interpreter();
  vTaskDelete(NULL);
}

void program_execution_new_task(void *args){
  MEMORY *M = &(memory[current_client_number]);
  program_execution();
  M->is_input_accept    = true;
  M->is_prompt_request  = true;
  vTaskDelete(NULL);
}

/*
 * オープニングメッセージの送信
 */
void send_starting_message(void){
  telnet_service[current_client_number].println("");
  telnet_service[current_client_number].printf("ESP32 BASIC version %s Copyright 2024 by Yomi-Ya Channel.\n", VERSION_NUMBER);
}
/*
 * Ready promptの送信
 */
void send_ready_prompt(void){
  MEMORY *M = &(memory[current_client_number]);
  M->is_prompt_request  = false;

  telnet_service[current_client_number].println("");
  telnet_service[current_client_number].printf("T%d:Ready\n", current_client_number);
}

/*
 * BASICを終了し、回線を切断する。
 */
void quit_and_logoff(void){
  free_basic_memory();

  telnet_service[current_client_number].println("Bye...");
  telnet_service[current_client_number].stop();
  Serial.println("Disconnected.");
}