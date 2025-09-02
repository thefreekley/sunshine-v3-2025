#define CLK 2
#define DT 3
#define SW 7

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <EEPROM.h>
#include <IRremote.h>
#include "GyverEncoder.h"

#define MAX_MODE  48
#define MAX_DEVICE_ID 8

RF24 radio(10, 9); // CE, CSN
const byte address[6] = "00001";

IRrecv irrecv(6);
decode_results results;

Encoder enc1(CLK, DT, SW);


byte wrapValue(byte value, int step, byte minVal = 0, byte maxVal = 124) {
    int tmp = value + step;
    if (tmp > maxVal) tmp = minVal;
    if (tmp < minVal) tmp = maxVal;
    return (byte)tmp;
}





byte current_slave_id = 0; // 0 - all, 1..6
byte arr_light_value[7] = {0};
byte arr_light_old_value[7] = {0};
byte arr_mode_value[7] = {0};
byte arr_gradient_up[7] = {0};
byte arr_gradient_down[7] = {0};
byte arr_color[7] = {0};
byte arr_color_sparkles[7] = {0};

void loadEEPROM() {
  current_slave_id = EEPROM.read(0);
  for (byte i = 0; i < 7; i++) {
    arr_light_value[i]     = EEPROM.read(1 + i);
    arr_light_old_value[i] = EEPROM.read(8 + i);
    arr_mode_value[i]      = EEPROM.read(15 + i);
    arr_gradient_up[i]     = EEPROM.read(22 + i);
    arr_gradient_down[i]   = EEPROM.read(29 + i);
    arr_color[i]           = EEPROM.read(36 + i);
    arr_color_sparkles[i]  = EEPROM.read(43 + i);
  }
}



void saveToEEPROM(byte slave_id) {
  if (slave_id > 6) return; // безпечна перевірка

  EEPROM.update(1  + slave_id, arr_light_value[slave_id]);
  EEPROM.update(8  + slave_id, arr_light_old_value[slave_id]);
  EEPROM.update(15 + slave_id, arr_mode_value[slave_id]);
  EEPROM.update(22 + slave_id, arr_gradient_up[slave_id]);
  EEPROM.update(29 + slave_id, arr_gradient_down[slave_id]);
  EEPROM.update(36 + slave_id, arr_color[slave_id]);
  EEPROM.update(43 + slave_id, arr_color_sparkles[slave_id]);
}

void sendCommand(byte info) {
  radio.write(&current_slave_id, sizeof(current_slave_id));
  delay(100);
  radio.write(&info, sizeof(info));
}

void sendCommandColor(byte color1 = 0, byte color2 = 0){
  byte ending1 = 253;
  byte ending2 = 252;
  byte curr_mode = 27 + arr_mode_value[current_slave_id];
  radio.write(&current_slave_id, sizeof(current_slave_id));
  delay(100);
  radio.write(&curr_mode, sizeof(curr_mode));
  delay(100);
  radio.write(&ending1, sizeof(ending1));
  delay(100);
  radio.write(&color1, sizeof(color1));
  if(color2!=0){
    delay(100);
    radio.write(&ending2, sizeof(ending2));
  
    delay(100);
    radio.write(&color2, sizeof(color2));
  }
}






void setup() {
  Serial.begin(9600);

  radio.begin();
  radio.setAutoAck(true);
  radio.setRetries(0, 15);
  radio.enableAckPayload();
  radio.setPayloadSize(1);
  radio.openWritingPipe(address);
  radio.setChannel(0x60);
  radio.setPALevel(RF24_PA_MAX);
  radio.setDataRate(RF24_2MBPS);
  radio.stopListening();

  irrecv.enableIRIn();

  enc1.setType(TYPE2);   // з кнопкою, зручний тип

  // --- Читаємо з EEPROM ---
  current_slave_id = EEPROM.read(0);
  for (byte i = 0; i < 7; i++) {
    arr_light_value[i]     = EEPROM.read(1 + i);
    arr_light_old_value[i] = EEPROM.read(8 + i);
    arr_mode_value[i]      = EEPROM.read(15 + i);
  }
} 

//16748655 - light decrement
//16758855 - light increment
//16775175 - light off
//16756815 - light on
//16750695 - R
//16767015 - G
//16746615 - B 
//16754775 - W
//16771095 - 31
//16730295 -32
//16738455 - 33
//16712445 - 41
//16730295 - 42
//16738455 - 43
//16711935 - 44 strobe
//16732335 - 51
//16742535 - 52
//16720095 - 53
//16734375 - 54 fade
//16726215 - 61
//16722135 - 62
//16773135 - 63
//16724175 -64 smooth



 




void loop() {
  enc1.tick();


  if (irrecv.decode(&results)) {
    unsigned long code = results.value;
    Serial.println(code);
      
    byte old_slave_id = current_slave_id;
//    if (code == 16720605) current_slave_id = 1; // 1
//    else if (code == 16761405) current_slave_id = 2; // 2
//    else if (code == 16769055) current_slave_id = 3; // 3
//    else if (code == 16748655) current_slave_id = 4; // 4
//    else if (code == 16738455) current_slave_id = 5; // 5
//    else if (code == 16756815) current_slave_id = 6; // 6
//    else if (code == 16736925) current_slave_id = 0; // All

    

  if (code == 16720605) current_slave_id = wrapValue(current_slave_id,-1,0,MAX_DEVICE_ID); //1
  else if (code == 16761405) current_slave_id = wrapValue(current_slave_id,1,0,MAX_DEVICE_ID); //1

    if (current_slave_id != old_slave_id) {
      EEPROM.update(0, current_slave_id);
      sendCommand(254); // показує активний ID
    }    

    // --- ON ---
     if (code == 16753245) {
      if (arr_light_old_value[current_slave_id] > 0) 
        arr_light_value[current_slave_id] = arr_light_old_value[current_slave_id];
      else 
        arr_light_value[current_slave_id] = 255;

      EEPROM.update(1 + current_slave_id, arr_light_value[current_slave_id]);
      sendCommand(9 + arr_light_value[current_slave_id] / 15);
    }

    // --- OFF ---
    else if (code == 16769565) {
      arr_light_old_value[current_slave_id] = arr_light_value[current_slave_id];
      arr_light_value[current_slave_id] = 0;

      EEPROM.update(7 + current_slave_id, arr_light_old_value[current_slave_id]);
      EEPROM.update(1 + current_slave_id, arr_light_value[current_slave_id]);
      sendCommand(9 + arr_light_value[current_slave_id] / 15);
    }

    // --- Наступний режим ---
    else if (code == 16743045) {
      if (arr_mode_value[current_slave_id] < MAX_MODE) arr_mode_value[current_slave_id]++;
      else arr_mode_value[current_slave_id] = 0;

      EEPROM.update(13 + current_slave_id, arr_mode_value[current_slave_id]);
      sendCommand(27 + arr_mode_value[current_slave_id]);
    }

    // --- Попередній режим ---
    else if (code == 16724175) {
      if (arr_mode_value[current_slave_id] > 0) arr_mode_value[current_slave_id]--;
      else arr_mode_value[current_slave_id] = MAX_MODE;

      EEPROM.update(13 + current_slave_id, arr_mode_value[current_slave_id]);
      sendCommand(27 + arr_mode_value[current_slave_id]);
    }

    // --- Яскравість + ---
    else if (code == 16734885) {
      if (arr_light_value[current_slave_id] < 255) arr_light_value[current_slave_id] += 15;
      else arr_light_value[current_slave_id] = 255;

      EEPROM.update(1 + current_slave_id, arr_light_value[current_slave_id]);
      sendCommand(9 + arr_light_value[current_slave_id] / 15);
    }

    // --- Яскравість - ---
    else if (code == 16716015) {
      if (arr_light_value[current_slave_id] > 0) arr_light_value[current_slave_id] -= 15;
      else arr_light_value[current_slave_id] = 0;

      EEPROM.update(1 + current_slave_id, arr_light_value[current_slave_id]);
      sendCommand(9 + arr_light_value[current_slave_id] / 15);
    }

    irrecv.resume();
  }

  // ====== ЕНКОДЕР ======
  if (enc1.isRight()) {
    if (arr_light_value[current_slave_id] < 255) arr_light_value[current_slave_id] += 15;
    else arr_light_value[current_slave_id] = 255;
    EEPROM.update(1 + current_slave_id, arr_light_value[current_slave_id]);
    sendCommand(9 + arr_light_value[current_slave_id] / 15);
  }

  if (enc1.isLeft()) {
    if (arr_light_value[current_slave_id] > 0) arr_light_value[current_slave_id] -= 15;
    else arr_light_value[current_slave_id] = 0;
    EEPROM.update(1 + current_slave_id, arr_light_value[current_slave_id]);
    sendCommand(9 + arr_light_value[current_slave_id] / 15);
  }

  if (enc1.isRightH()) {
    if (arr_mode_value[current_slave_id] < MAX_MODE) arr_mode_value[current_slave_id]++;
    else arr_mode_value[current_slave_id] = 0;
    EEPROM.update(15 + current_slave_id, arr_mode_value[current_slave_id]);
    sendCommand(27 + arr_mode_value[current_slave_id]);
  }

  if (enc1.isLeftH()) {
    if (arr_mode_value[current_slave_id] > 0) arr_mode_value[current_slave_id]--;
    else arr_mode_value[current_slave_id] = MAX_MODE;
    EEPROM.update(15 + current_slave_id, arr_mode_value[current_slave_id]);
    sendCommand(27 + arr_mode_value[current_slave_id]);
  }

  if (enc1.isClick()) {
    if (arr_light_value[current_slave_id] > 0) {
      arr_light_old_value[current_slave_id] = arr_light_value[current_slave_id];
      arr_light_value[current_slave_id] = 0;
    } else {
      if (arr_light_old_value[current_slave_id] > 0) arr_light_value[current_slave_id] = arr_light_old_value[current_slave_id];
      else arr_light_value[current_slave_id] = 255;
    }
    EEPROM.update(8 + current_slave_id, arr_light_old_value[current_slave_id]);
    EEPROM.update(1 + current_slave_id, arr_light_value[current_slave_id]);
    sendCommand(9 + arr_light_value[current_slave_id] / 15);
  }

  if (enc1.isDouble()) {
    current_slave_id++;
    if (current_slave_id > 6) current_slave_id = 0;
    EEPROM.update(0, current_slave_id);
    sendCommand(254); // індикація нового ID
  }

  // ====== IR ======
  if (irrecv.decode(&results)) {
    unsigned long code = results.value;
    // тут залишаєш свою IR-логіку як у тебе було
    irrecv.resume();
  }
}





















































//
//if(arr_mode_value[current_slave_id] == 0){
//    if (code == 16769055 || code == 16738455){ // 3 5
//        arr_color[current_slave_id] = wrapValue(arr_color[current_slave_id], -1);
//        sendCommandColor(arr_color[current_slave_id] +126);
//        saveToEEPROM(current_slave_id);
//    }
//    if (code == 16748655 || code == 16756815){ //4 6
//        arr_color[current_slave_id] = wrapValue(arr_color[current_slave_id], +1);
//        sendCommandColor(arr_color[current_slave_id] +126);
//        saveToEEPROM(current_slave_id);
//    }
//}
//else if(arr_mode_value[current_slave_id] == 1){
//    if (code == 16769055){ // 3
//        arr_gradient_up[current_slave_id] = wrapValue(arr_gradient_up[current_slave_id], -1);
//        sendCommandColor(arr_gradient_up[current_slave_id] +126, arr_gradient_down[current_slave_id] +126);
//        saveToEEPROM(current_slave_id);
//    }
//    if (code == 16738455){ //5
//        arr_gradient_down[current_slave_id] = wrapValue(arr_gradient_down[current_slave_id], -1);
//        sendCommandColor(arr_gradient_up[current_slave_id] +126, arr_gradient_down[current_slave_id] +126);
//        saveToEEPROM(current_slave_id);
//    }
//    if (code == 16748655){ //4
//        arr_gradient_up[current_slave_id] = wrapValue(arr_gradient_up[current_slave_id], +1);
//        sendCommandColor(arr_gradient_up[current_slave_id] +126, arr_gradient_down[current_slave_id] +126);
//        saveToEEPROM(current_slave_id);
//    }
//    if (code == 16756815){ //6
//        arr_gradient_down[current_slave_id] = wrapValue(arr_gradient_down[current_slave_id], +1);
//        sendCommandColor(arr_gradient_up[current_slave_id] +126, arr_gradient_down[current_slave_id] +126);
//        saveToEEPROM(current_slave_id);
//    } 
//}
//else if(arr_mode_value[current_slave_id] == 2){
//    if (code == 16769055 || code == 16738455){ // 3 5
//        arr_color_sparkles[current_slave_id] = wrapValue(arr_color_sparkles[current_slave_id], -1);
//        sendCommandColor(arr_color_sparkles[current_slave_id] +126);
//        saveToEEPROM(current_slave_id);
//    }
//    if (code == 16748655 || code == 16756815){ //4 6
//        arr_color_sparkles[current_slave_id] = wrapValue(arr_color_sparkles[current_slave_id], +1);
//        sendCommandColor(arr_color_sparkles[current_slave_id] +126);
//        saveToEEPROM(current_slave_id);
//    }
//}
