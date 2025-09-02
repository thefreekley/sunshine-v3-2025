
byte light_value = 120;
byte mode_value = 1;

#define ID_DEVICE 1
#define MAX_MODE 48

#include <EEPROM.h>

const int EEPROM_LIGHT_ADDR = 50;
const int EEPROM_MODE_ADDR = 55;


#include <EEPROM.h>

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

RF24 radio(10, 9); // CE, CSN

const byte address[6] = "00001";
byte number = 0;




unsigned long highlightUntil = 0;


// настройки ленты
#define NUM_LEDS 120  //количество светодиодов
#define LED_PIN 8  //пин ленты
// настройки пламени
#define HUE_START_F_LINE 3  //начальный цвет огня (0 красный, 80 зелёный, 140 молния, 190 розовый)
#define HUE_GAP_F_LINE_F_LINE 18  //коэффициент цвета огня (чем больше - тем дальше заброс по цвету)
#define SMOOTH_K_F_LINE 0.15  //коэффициент плавности огня
#define MIN_BRIGHT_F_LINE 80  //мин. яркость огня
#define MAX_BRIGHT_F_LINE 255  //макс. яркость огня
#define MIN_SAT_F_LINE 245  //мин. насыщенность
#define MAX_SAT_F_LINE 255  //макс. насыщенность
// для разработчиков
#define ZONE_AMOUNT_F_LINE NUM_LEDS  //количество зон
byte zoneValues_F_LINE[ZONE_AMOUNT_F_LINE];  //исправлено название
byte zoneRndValues_F_LINE[ZONE_AMOUNT_F_LINE];
///////////////////////////////////////////////////////
#define FIRE_PALETTE_F_Linear 0  //разные типы огня (0 - 3). Попробуй их все! =)
//////////////////////////////////////////////////////
// настройки пламени
#define HUE_GAP_FLN 40  //заброс по hue
#define FIRE_STEP_FLN 25  //шаг изменения "языков" пламени
#define HUE_START_FLN 5  //начальный цвет огня (0 красный, 80 зелёный, 140 молния, 190 розовый)
#define HUE_COEF_FLN 0.7  //коэффициент цвета огня (чем больше - тем дальше заброс по цвету)
#define SMOOTH_K_FLN 0.15  //коэффициент плавности огня
#define MIN_BRIGHT_FLN 200  //мин. яркость огня
#define MAX_BRIGHT_FLN 255  //макс. яркость огня
#define MIN_SAT_FLN 180  //мин. насыщенность
#define MAX_SAT_FLN 255  //макс. насыщенность
#define ZONE_AMOUNT_FLN NUM_LEDS  //количество зон
byte zoneValues_FLN[ZONE_AMOUNT_FLN];
byte zoneRndValues_FLN[ZONE_AMOUNT_FLN];
int counter_FLN = 0;
///////////////////////////////////////////////////////////////
// настройки зон
#define ZONE_AMOUNT_FLZ 4  //количество зон
#define ZONE_K_FLZ 0.08  //плавность движения зон
#define ZONE_MAX_SHIFT_FLZ 10
// настройки пламени
#define HUE_START_FLZ 5  //начальный цвет огня (0 красный, 80 зелёный, 140 молния, 190 розовый)
#define HUE_COEF_FLZ 0.7  //коэффициент цвета огня (чем больше - тем дальше заброс по цвету)
#define SMOOTH_K_FLZ 0.2  //коэффициент плавности огня
#define MIN_BRIGHT_FLZ 90  //мин. яркость огня
#define MAX_BRIGHT_FLZ 255  //макс. яркость огня
#define MIN_SAT_FLZ 200  //мин. насыщенность
#define MAX_SAT_FLZ 255  //макс. насыщенность
#define ZONE_SIZE_FLZ NUM_LEDS / ZONE_AMOUNT_FLZ
float zoneValues_FLZ[ZONE_AMOUNT_FLZ];
byte zoneRND_FLZValues_FLZ[ZONE_AMOUNT_FLZ];
float zoneShift_FLZ[ZONE_AMOUNT_FLZ - 1];
int8_t zoneRND_FLZ[ZONE_AMOUNT_FLZ - 1];
/////////////////////////////////////////////////////
// настройки пламени
#define HUE_GAP_FLP 21  //заброс по hue
#define FIRE_STEP_FLP 15  //шаг огня
#define HUE_START_FLP 0  //начальный цвет огня (0 красный, 80 зелёный, 140 молния, 190 розовый)
#define MIN_BRIGHT_FLP 70  //мин. яркость огня
#define MIN_BRIGHT_FLP 255  //макс. яркость огня
#define MIN_SAT_FLP 245  //мин. насыщенность
#define MAX_SAT_FLP 255  //макс. насыщенность
int counter_FLP = 0;
/////
byte active_move_detector = 0;

//
///////////////////////////////////////////////////////
#define ORDER_GRB  //порядок цветов ORDER_GRB / ORDER_RGB / ORDER_BRG
#define COLOR_DEBTH 2  //цветовая глубина: 1, 2, 3 (в байтах)
#include <FastLED.h>


#include <microLED.h>
LEDdata leds[NUM_LEDS];
CRGB leds1[NUM_LEDS];
microLED strip(leds, NUM_LEDS, LED_PIN);
CRGBPalette16 gPal;
CRGBPalette16 firePalette;


//CRGB leds_gradient[NUM_LEDS]; // Змінено назву масиву
#define FOR_i(from, to) for(int i = (from); i < (to); i++)
#define FOR_j(from, to) for(int j = (from); j < (to); j++)

void fireTick_FLN();
void fireTick();
void fireTick_F_LINE();
CRGB getFireColor_FLN(int val);
LEDdata getFireColor_FLZ(int val);
//void fireTick_F_Linear();
void randomizeZones_FLZ();

byte current_id = 0; 
// Визначаємо структуру перед використанням
struct Triple {
  uint8_t a;
  uint8_t b;
  uint8_t c;
};

void setup() {
   radio.begin();
  radio.setAutoAck(true);
  radio.setRetries(0, 15);
  radio.enableAckPayload();
  radio.setPayloadSize(1);

  radio.openReadingPipe(0, address);
  radio.setChannel(0x60);
  radio.setPALevel(RF24_PA_MAX);
  radio.setDataRate(RF24_2MBPS);

  radio.startListening();

Serial.begin(9600);
  current_id = EEPROM.read(0);       // адресу можна вибрати
  mode_value  = EEPROM.read(1);
  light_value  = EEPROM.read(2);


  if(mode_value> MAX_MODE ) mode_value = 0;

strip.setBrightness(255);
FastLED.addLeds<WS2812B, LED_PIN, RGB>(leds1, NUM_LEDS);
if (FIRE_PALETTE_F_Linear == 0) gPal = HeatColors_p;
else if (FIRE_PALETTE_F_Linear == 1) gPal = CRGBPalette16( CRGB::Black, CRGB::Red, CRGB::Yellow, CRGB::White);


else if (FIRE_PALETTE_F_Linear == 2) gPal = CRGBPalette16( CRGB::Black, CRGB::Blue, CRGB::Aqua, CRGB::White);
else if (FIRE_PALETTE_F_Linear == 3) gPal = CRGBPalette16( CRGB::Black, CRGB::Red, CRGB::White);
////////////////////////////////////////
randomSeed(analogRead(0));
counter_FLN = random(0, 30000);
firePalette = CRGBPalette16(
 getFireColor_FLN(0 * 16), getFireColor_FLN(1 * 16),
 getFireColor_FLN(2 * 16), getFireColor_FLN(3 * 16),
  getFireColor_FLN(4 * 16), getFireColor_FLN(5 * 16),
   getFireColor_FLN(6 * 16), getFireColor_FLN(7 * 16), 
   getFireColor_FLN(8 * 16), getFireColor_FLN(9 * 16), 
   getFireColor_FLN(10 * 16), getFireColor_FLN(11 * 16), 
   getFireColor_FLN(12 * 16), getFireColor_FLN(13 * 16), 
   getFireColor_FLN(14 * 16), getFireColor_FLN(15 * 16) ); 
///////////////////////////////////////////////////

}



// Функція повертає комбінацію для індексу 0..124
Triple getCombination(int index) {
  if (index < 0) index = 0;
  if (index > 124) index = 124; // 125 комбінацій: 0..124

  Triple t;
  t.a = index / 25 + 1;        // 0..4 -> +1 => 1..5
  t.b = (index / 5) % 5 + 1;   // 0..24/5 -> 0..4 -> +1 => 1..5
  t.c = index % 5 + 1;         // 0..4 -> +1 => 1..5
  return t;
}

boolean first_flag = false;
boolean second_flag = false;
byte first_index_color = 0;
byte second_index_color = 0;

byte gr_color_up_1 = 0;
byte gr_color_up_2 = 0;
byte gr_color_up_3 = 0;


byte gr_color_down_1 = 0;
byte gr_color_down_2 = 0;
byte gr_color_down_3 = 0;





void loop() {

  Triple tr1 = getCombination(first_index_color);
  Triple tr2 = getCombination(second_index_color);

   if (radio.available()) {
    byte get_info;
    radio.read(&get_info, sizeof(get_info));
  
      Serial.print(first_index_color);
  Serial.print(" ");
  Serial.println(second_index_color);
  
    Serial.println(get_info);

    if(first_flag){
       first_index_color = get_info-126;
       first_flag = false;
    }
    if(second_flag){
       second_index_color = get_info-126;
       second_flag = false;
    }
    
    if(get_info == 253) first_flag = true;
    if(get_info == 252) second_flag = true;
    
     
    if (get_info <= 6) {
        current_id = get_info;
         EEPROM.update(0, current_id); // збереження
    } 
    else if (get_info >= 27 && get_info <= 27 + MAX_MODE) {
        mode_value = get_info - 27;
         EEPROM.update(1, mode_value); // збереження
         
         memset(leds1, 0, NUM_LEDS * sizeof(CRGB));
         FastLED.show();
    } 
    else if (get_info >= 9 && get_info <= 26) {
        light_value = (get_info - 9) * 15;
        EEPROM.update(2, light_value); // збереження
    }

    if (get_info == 254 && (current_id == ID_DEVICE || current_id == 0)) {
           fill_solid(leds1, NUM_LEDS, CRGB::Red);  // заповнити стрічку зеленим
           FastLED.show();
           delay(1000);
           memset(leds1, 0, NUM_LEDS * sizeof(CRGB));
    }
}

  
  //Serial.println(first_index_color);

     switch (mode_value) {
  
  case 0: movingGradient(CRGB(tr1.a, tr1.b, tr1.c), CRGB(tr1.a, tr1.b, tr1.c)); break;
  case 1: movingGradient(CRGB(tr1.a, tr1.b, tr1.c), CRGB(tr2.a, tr2.b, tr2.c));break;
  case 2:  fireTick_F_LINE(); break;     // 0  - Fire F_LINE
  case 3:  fireTick_FLN(); break;        // 2  - Fire FLN
  case 4:  fxFire(); break;              // 3  - Fire fxFire
  case 5:  fireTick_FLP(); break;        // 5  - Fire FLP

  // 🌈 Райдуга
  case 6:  rainbow1(); break;            // 6  - Rainbow

  // ✨ Sparkles / Twinkle
  case 7: TwinklePixels(0, 0, 1000, 5); break;   // 22 - White, freq 1000
  case 8: TwinklePixels(0, 0, 2000, 5); break;   // 23 - White, freq 2000
  case 9: TwinklePixels(0, 0, 3000, 5); break;   // 24 - White, freq 3000
  case 10: TwinklePixels(70, 180, 3000, 5); break;// 25 - Green tone
  case 11: TwinklePixels(130, 255, 1000, 5); break;// 26 - Blue tone
  case 12: TwinklePixels(130, 0, 2000, 5); break; // 27 - Blue low sat
  case 13: TwinklePixels(130, 0, 3000, 5); break; // 28 - Blue low sat 2
  case 14: TwinklePixels(150, 255, 1000, 5); break;// 29 - Violet tone
  case 15: TwinklePixels(150, 0, 2000, 5); break; // 30 - Violet low sat
  case 16: TwinklePixels(150, 0, 3000, 5); break; // 31 - Violet low sat 2
  case 17: TwinklePixels(200, 255, 1000, 5); break;// 32 - Aqua tone
  case 18: TwinklePixels(200, 0, 2000, 5); break; // 33 - Aqua low sat
  case 19: TwinklePixels(200, 0, 3000, 5); break; // 34 - Aqua low sat 2
  case 20: TwinklePixels(255, 255, 1000, 5); break;// 35 - White bright
  case 21: TwinklePixels(200, 0, 2000, 5); break; // 36 - Duplicate?
  case 22: TwinklePixels(200, 0, 3000, 5); break; // 37 - Duplicate?


   // 🌌 Градієнти
 // Прості базові кольори

case 23: movingGradient(CRGB(0, 255, 0), CRGB(0, 139, 0)); break;        // 36 - чисто червоний
case 24: movingGradient(CRGB::Orange, CRGB(255, 140, 0)); break;   // 23 - Orange shades light жовтий
case 25: movingGradient(CRGB(255, 255, 0), CRGB(255, 165, 0)); break;     // Жовтий 

case 26: movingGradient(CRGB::Red, CRGB(200, 0, 0)); break;       // 21 - Red shades light зелений 
case 27: movingGradient(CRGB(255, 140, 0), CRGB(255, 69, 0)); break;      // Зеленовато жовтий


case 28: movingGradient(CRGB::Red, CRGB::Blue); break;             // 28 - Red → Blue синій зелений
case 29: movingGradient(CRGB(255, 0, 0), CRGB(200, 50, 50)); break;   // 30 - Red deep зелений

case 30: movingGradient(CRGB::Purple, CRGB(148, 0, 211)); break;   // 26 - Purple shades light голубий 
case 31: movingGradient(CRGB(75, 0, 130), CRGB(138, 43, 226)); break;     // Синій - синьо білий
case 32: movingGradient(CRGB(199, 21, 133), CRGB(148, 0, 211)); break;    // простий синьо-бірюзовий колір
case 33: movingGradient(CRGB(255, 69, 0), CRGB(255, 105, 180)); break; // зелений світло голубий
case 34: movingGradient(CRGB(255, 105, 180), CRGB(255, 20, 147)); break; // світло голубий
case 35: movingGradient(CRGB::Blue, CRGB(50, 50, 255)); break;     // 25 - Blue shades light синій



case 36: movingGradient(CRGB(0, 255, 255), CRGB(255, 20, 147)); break; // 31 - Cyan → Pink розовий бірюзовий
case 37: movingGradient(CRGB(0, 255, 127), CRGB(50, 205, 50)); break;     // розовий - пастельний
case 38: movingGradient(CRGB(50, 205, 50), CRGB(34, 139, 34)); break;     // розовий
case 39: movingGradient(CRGB(0, 128, 128), CRGB(0, 255, 255)); break;     // Розовий
case 40: movingGradient(CRGB(64, 224, 208), CRGB(0, 139, 139)); break; // білорожевий

case 41: movingGradient(CRGB(145, 15, 29), CRGB(10, 200, 255)); break; // 29 - Custom 1 зелений розовий

case 42: movingGradient(CRGB(255, 182, 193), CRGB(173, 216, 230)); break; // 32 - Pink → Light Blue
case 43: movingGradient(CRGB(240, 230, 140), CRGB(152, 251, 152)); break; // 33 - Yellow → Green pastel
case 44: movingGradient(CRGB(218, 112, 214), CRGB(135, 206, 250)); break; // 34 - Violet → Sky Blue білий

case 45: movingGradient(CRGB(0, 255, 80), CRGB(0, 220, 0));  break;        // 36 - чисто червоний
case 46: movingGradient(CRGB(0, 255, 80), CRGB(0, 220, 0));  break;        // 36 - чисто червоний

// Додаткові цікаві градієнти


}


 stay_ease();

}

void stay_ease(){
  static byte new_light_value = 0;
  
 
  //Serial.println(String(bright) + "-n  " + String(new_bright));
  if(millis()%5){
  if(light_value!=new_light_value){
  if(light_value<new_light_value)new_light_value--;
  else new_light_value++;
  }
  }
  
 FastLED.setBrightness(new_light_value);
 strip.setBrightness(new_light_value);
}


bool gReverseDirection = false;

#define COOLING  100
#define SPARKING 80

// Змінна для таймінгу без delay()
unsigned long prevMillis = 0;
const unsigned long fireInterval = 30;


void fxFire() {
  unsigned long currentMillis = millis();
  if (currentMillis - prevMillis >= fireInterval) {
    prevMillis = currentMillis;
    Fire2012();
    FastLED.show();
  }
}

void Fire2012() {
  static byte heat[NUM_LEDS];

  // Крок 1. Охолодження
  for (int i = 0; i < NUM_LEDS; i++) {
    heat[i] = qsub8(heat[i], random8(0, ((COOLING * 10) / NUM_LEDS) + 2));
  }

  // Крок 2. Тепло рухається вгору
  for (int k = NUM_LEDS - 1; k >= 2; k--) {
    heat[k] = (heat[k - 1] + heat[k - 2] + heat[k - 2]) / 3;
  }

  // Крок 3. Іскри внизу
  if (random8() < SPARKING) {
    int y = random8(7);
    heat[y] = qadd8(heat[y], random8(160, 255));
  }

  // Крок 4. Перетворення в колір
  for (int j = 0; j < NUM_LEDS; j++) {
    CRGB color = HeatColor(heat[j]);
    int pixelnumber = gReverseDirection ? (NUM_LEDS - 1) - j : j;
    leds1[pixelnumber].r = color.g;  // колір green → red
leds1[pixelnumber].g = color.r;  // колір red → green
leds1[pixelnumber].b = color.b;
  }
}


// Структура для стану кожного пікселя
struct Pixel {
  uint8_t intensity = 0;       // Яскравість (0-255)
  bool active = false;         // Активний чи ні
  unsigned long lastActiveTime = 0; // Час активації
};

Pixel pixelStates[NUM_LEDS / 5];  

unsigned long previousMillis_stars = 0;
const uint16_t interval_stars = 5;  // інтервал оновлення

// Прототип (якщо хочеш визначити функцію після loop())
//void TwinklePixels(uint8_t Color, uint8_t ColorSaturation, uint16_t PixelVolume, uint8_t FadeStep);

// Якщо ти визначяєш функцію ПІСЛЯ loop(), розкоментуй прототип вище.

void TwinklePixels(uint8_t Color, uint8_t ColorSaturation, uint16_t PixelVolume, uint8_t FadeStep) {
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis_stars < interval_stars) return;
  previousMillis_stars = currentMillis;

  // Пробігаємось по кожному п'ятому пікселю (індекси 0,5,10,...)
  for (uint16_t idx = 0; idx < NUM_LEDS; idx += 5) {
    uint16_t slot = idx / 5;             // індекс у pixelStates
    Pixel &p = pixelStates[slot];        // посилання для зручності

    // випадкова активація (перевіряємо PixelVolume>0 щоб уникнути random(0))
    if (PixelVolume > 0 && random(PixelVolume) < 2 && !p.active) {
      p.active = true;
      p.intensity = 0;
      p.lastActiveTime = currentMillis;
    }

    // якщо активний — піднімаємо інтенсивність, потім деактивуємо по часу
    if (p.active) {
      if (p.intensity < 255) p.intensity = qadd8(p.intensity, FadeStep);
      if (currentMillis - p.lastActiveTime > 500) p.active = false; // 0.5s
    } else {
      // згасання
      if (p.intensity > 0) p.intensity = qsub8(p.intensity, FadeStep);
    }

    // встановлюємо колір у відповідний LED
    leds1[idx] = CHSV(Color, ColorSaturation, p.intensity);
  }

  FastLED.show();
}




#define SPEED 35  //Час в мілісекундах між оновленнями
uint8_t shift = 0;  //Зміщення градієнта
unsigned long lastUpdate = 0;  //Час останнього оновлення
// Функція плавного руху градієнта з параметрами кольорів
void movingGradient(CRGB color1, CRGB color2) {
unsigned long currentTime = millis();
if (currentTime - lastUpdate >= SPEED) {  //Перевіряємо, чи час оновити
lastUpdate = currentTime;
 for (int i = 0; i < NUM_LEDS; i++) {
   float angle = (float(i + shift) / NUM_LEDS) * 3.14159 * 2; 
    //Від 0 до 2π // Інтерполяція між двома кольорами
     leds1[i].r = int(((sin(angle) + 1.0) / 2.0) * (color2.r - color1.r) + color1.r);
      leds1[i].g = int(((sin(angle) + 1.0) / 2.0) * (color2.g - color1.g) + color1.g);
       leds1[i].b = int(((sin(angle) + 1.0) / 2.0) * (color2.b - color1.b) + color1.b); 
       } FastLED.show(); shift = (shift + 1) % NUM_LEDS; // Плавне циклічне зміщення градієнта
}
}


unsigned long previousMillis = 0;
const int interval = 15;  //Інтервал в мілісекундах
void rainbow1() {
static int j = 0;
unsigned long currentMillis = millis();
if (currentMillis - previousMillis >= interval) {
previousMillis = currentMillis;
  for (int i = 0; i < NUM_LEDS; i++) { leds1[i] = Scroll((i * 256 / NUM_LEDS + j) % 256);
   }
    FastLED.show(); j++; 
    if (j >= 256) { j = 0; } //Перезапуск циклу
}
}


CRGB Scroll(int pos) {
CRGB color (0,0,0);
if(pos < 85) {
color.g = 0; color.r = ((float)pos / 85.0f) * 255.0f; color.b = 255 - color.r; 
} else if(pos < 170) {
color.g = ((float)(pos - 85) / 85.0f) * 255.0f; color.r = 255 - color.g; color.b = 0; 
} else if(pos < 256) {
color.b = ((float)(pos - 170) / 85.0f) * 255.0f; color.g = 255 - color.b; color.r = 1; 
}
return color;
}

////
void fireTick_FLP() {
static uint32_t prevTime;
// двигаем пламя
if (millis() - prevTime > 20) {
prevTime = millis(); int thisPos = 0, lastPos = 0;
 FOR_i(0, NUM_LEDS) { 
  leds[i] = getFireColor_FLP((inoise8(i * FIRE_STEP_FLP, counter_FLP))); 
  } 
  counter_FLP += 20; strip.show(); 
}
}
// возвращает цвет огня для одного пикселя
LEDdata getFireColor_FLP(int val) {
// чем больше val, тем сильнее сдвигается цвет, падает насыщеность и растёт яркость
return mHSV(
  HUE_START_FLP + map(val, 0, 255, 0, HUE_GAP_FLP),  // H
  constrain(map(val, 0, 255, MAX_SAT_FLP, MIN_SAT_FLP), 0, 255), // S
  constrain(map(val, 0, 255, MIN_BRIGHT_FLP, MIN_BRIGHT_FLP), 0, 255) // V
);
}
/////////////////////////////////////////////////////////////////////////////////


//void randomizeZones_FLZ() {
//static uint32_t prevTime, prevTime2;
//// задаёт направление движения зон
//if (millis() - prevTime >= 800) {
//prevTime = millis(); FOR_i(0, ZONE_AMOUNT_FLZ - 1) { 
//  if (abs(zoneShift_FLZ[i] - zoneRND_FLZ[i]) < 2) zoneRND_FLZ[i] = random(-ZONE_MAX_SHIFT_FLZ, ZONE_MAX_SHIFT_FLZ);
//   }
//
//
//}
//// движение зон
//if (millis() - prevTime2 >= 50) {
//prevTime2 = millis(); 
//FOR_i(0, ZONE_AMOUNT_FLZ - 1) { 
//  zoneShift_FLZ[i] += (zoneRND_FLZ[i] - zoneShift_FLZ[i]) * ZONE_K_FLZ;
// } 
//}
//}




void fireTick() {
static uint32_t prevTime, prevTime2;
// задаём направление движения огня
if (millis() - prevTime > 100) {
prevTime = millis(); FOR_i(0, ZONE_AMOUNT_FLZ) { zoneRND_FLZValues_FLZ[i] = random(0, 10); } 
}
// двигаем пламя
if (millis() - prevTime2 > 20) {
prevTime2 = millis(); int thisPos = 0,
 lastPos = 0;
  FOR_i(0, ZONE_AMOUNT_FLZ) { 
    zoneValues_FLZ[i] = (float)zoneValues_FLZ[i] * (1 - SMOOTH_K_FLZ) + (float)zoneRND_FLZValues_FLZ[i] * 10 * SMOOTH_K_FLZ;  
    //
    zoneValues_FLZ[i] = (zoneRND_FLZValues_FLZ[i] * 10 - zoneValues_FLZ[i]) * SMOOTH_K_FLZ;
     if (i < ZONE_AMOUNT_FLZ - 1) thisPos += ZONE_SIZE_FLZ + zoneShift_FLZ[i];
      else thisPos = NUM_LEDS; if (thisPos > NUM_LEDS) break; // вывести огонь 
      byte zoneHalf = (thisPos - lastPos) / 2; float valStep = (float)1 / zoneHalf; byte counter = 0; 
      FOR_j(lastPos, lastPos + zoneHalf) { counter++; if (j > NUM_LEDS) break;
       leds[j] = getFireColor_FLZ((float)zoneValues_FLZ[i] * counter * valStep);
        }
         counter = 0; FOR_j(lastPos + zoneHalf, thisPos) { 
          counter++; 
          if (j > NUM_LEDS) break;
           leds[j] = getFireColor_FLZ((float)zoneValues_FLZ[i] * (zoneHalf - counter) * valStep); 
           } // вывести цветные полосы //
           FOR_j(lastPos, thisPos) leds[j] = mHSV(i * 70, 255, 150); lastPos = thisPos; 
           } 
           strip.show();
}
}
// возвращает цвет огня для одного пикселя
LEDdata getFireColor_FLZ(int val) {
// чем больше val, тем сильнее сдвигается цвет, падает насыщеность и растёт яркость
return mHSV(
HUE_START_FLZ + val * HUE_COEF_FLZ,  //H 
constrain(map(val, 20, 60, MAX_SAT_FLZ, MIN_SAT_FLZ), 0, 255), // S 
constrain(map(val, 20, 60, MIN_BRIGHT_FLZ, MAX_BRIGHT_FLZ), 0, 255) // V 
);
}
/////////////////////////////////////////////////
void fireTick_FLN() {
static uint32_t prevTime;
// задаём направление движения огня
if (millis() - prevTime > 30) {
prevTime = millis(); FOR_i(0, NUM_LEDS) {  //
leds1[i] = getFireColor_FLN(inoise8(i * FIRE_STEP_FLN, i * FIRE_STEP_FLN, counter_FLN)); 
strip.setHEX(i, getPixColor(ColorFromPalette(firePalette, (inoise8(i * 15, counter_FLN)), 255, LINEARBLEND))); 
} counter_FLN += 20; strip.show();
}
}


CRGB getFireColor_FLN(int val) {
// чем больше val, тем сильнее сдвигается цвет, падает насыщеность и растёт яркость
return CHSV(
HUE_START_FLN + map(val, 0, 255, 0, HUE_GAP_FLN),  //H 
constrain(map(val, 0, 255, MAX_SAT_FLN, MIN_SAT_FLN), 0, light_value), // S 
constrain(map(val, 0, 255, MIN_BRIGHT_FLN, MAX_BRIGHT_FLN), 0, light_value) // V 
);
}

uint32_t getPixColor(CRGB thisPixel) {
return (((uint32_t)thisPixel.r << 16) | (thisPixel.g << 8) | thisPixel.b);
}
////////////////////////////////////////////////////////////////////////////////////////////
// ****** ОГОНЬ ******
// COOLING_F_Linear: How much does the air cool as it rises?
// Less COOLING_F_Linear = taller flames. More COOLING_F_Linear = shorter flames.
// Default 55, suggested range 20-100

// SPARKING_F_Linear: What chance (out of 255) is there that a new spark will be lit?
// Higher chance = more roaring fire. Lower chance = more flickery fire.
// Default 120, suggested range 50-200.

#define COOLING_F_Linear 55
#define SPARKING_F_Linear 120
//
//void fireTick_F_Linear() {
//static uint32_t prevTime;
//// задаём направление движения огня
//if (millis() - prevTime > 30) {
//prevTime = millis(); random16_add_entropy( random()); Fire2012WithPalette();  //run simulation frame, using palette colors strip.show();
//}
//}



void Fire2012WithPalette()
{
// Array of temperature readings at each simulation cell
static byte heat[NUM_LEDS];
// Step 1. Cool down every cell a little
for ( int i = 0; i < NUM_LEDS; i++) {
heat[i] = qsub8( heat[i], random8(0, ((COOLING_F_Linear * 10) / NUM_LEDS) + 2));


}
// Step 2. Heat from each cell drifts 'up' and diffuses a little
for ( int k = NUM_LEDS - 1; k >= 2; k--) {
heat[k] = (heat[k - 1] + heat[k - 2] + heat[k - 2] ) / 3; 
}
// Step 3. Randomly ignite new 'sparks' of heat near the bottom
if ( random8() < SPARKING_F_Linear ) {
int y = random8(7); heat[y] = qadd8( heat[y], random8(160, 255) ); 
}
// Step 4. Map from heat cells to LED colors
for ( int j = 0; j < NUM_LEDS; j++) {
// Scale the heat value from 0-255 down to 0-240 // for best results with color palettes. 
byte colorindex = scale8(heat[j], 240); strip.setHEX(j, getPixColor(ColorFromPalette(gPal, colorindex))); 
}
}




/////////////////////////////////////////////
void fireTick_F_LINE() {
static uint32_t prevTime, prevTime2;
if (millis() - prevTime > 100) {
prevTime = millis(); FOR_i(0, ZONE_AMOUNT_F_LINE) { zoneRndValues_F_LINE[i] = random(0, 10); } 
}
if (millis() - prevTime2 > 20) {
prevTime2 = millis(); FOR_i(0, ZONE_AMOUNT_F_LINE) { zoneValues_F_LINE[i] = (float)zoneValues_F_LINE[i] * (1 - SMOOTH_K_F_LINE) + (float)zoneRndValues_F_LINE[i] * 10 * SMOOTH_K_F_LINE; leds[i] = getFireColor_F_LINE(zoneValues_F_LINE[i]); } strip.show(); 
}
}



LEDdata getFireColor_F_LINE(int val) {
return mHSV(
HUE_START_F_LINE + map(val, 20, 60, 0, HUE_GAP_F_LINE_F_LINE),  //исправлено название переменной 
constrain(map(val, 20, 60, MAX_SAT_F_LINE, MIN_SAT_F_LINE), 0, 255),
 constrain(map(val, 20, 60, MIN_BRIGHT_F_LINE, MAX_BRIGHT_F_LINE), 0, 255) );
}
///////////////////////////////////////////////////
