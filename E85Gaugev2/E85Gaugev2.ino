/*
  For Lilygo T-Display-S3-Long
  Pulled form   nikthefix - 20th Dec 2023
  Modified driver code and example sketch using TFT_eSPI in 'sprite only mode'

  E85 Display for AUDI

  Versions:
  TFT_eSPI 2.5.34 - latest at time of writing
  ESP32 Arduino 3.0.0-alpha3 - latest at time of writing

  Notes:
  As the display doesn't implement a scan orientation hardware rotate - as far as I can see from the current datasheet - we need to use
  a soft matrix rotation to get a landscape view without messing with TFT_eSPI. This is implemented in lcd_PushColors_rotated_90().
  You can then use lcd_setRotation(2) which IS hardware implemented, to flip the whole thing upside down if you need.
  In this case you would need to manually flip your touch coordinates in getTouch()
  Code has been stripped down to support QSPI display only.

  Build Options:
  Board  ESP32-S3-Dev
  USB CDC On boot Enabled
  Flash Size 16MB
  Partition Scheme 16M Flash(3MB APP/9.9MB FATFS)
  PSRAM "OPI PSRAM"

  Since ESP32 Arduino 3.0.0-alpha3 is still pretty funky with a lot of existing Arduino driver code it may be necessary to downgrade to V2.xx as the project expands - in the short term

  ToDo:

  Tidy up display driver code. Much of what's there is redundant unless you decide to use it. But the compiler knows what's not needed so there is no penalty for keeping it there.
  This demo currently uses a full screen buffer/sprite to update the whole display at about 15FPS with SPI at 30Mhz. I will update the driver to allow a partial refresh for much faster animations etc.
  This has already been implemented in my LVGL odometer example and it makes a huge difference. I will migrate those changes to the TFT_eSPI scenario asap.


*/


#include "AXS15231B.h"
#include <TFT_eSPI.h> // library 
#include <Wire.h>
#include "pins_config.h"
//#include "fontM.h"
//#include "fontH.h"
//#include "fontS.h"
//#include "fontT.h"
//#include "yt.h"
#include "brightness.h"
#include "Hemi90.h"
#include "Hemi30.h"
#include "Arduino.h"
#include "Audi.h"
#include "034motorsport_logo_medium.h"
//#include "Preferences.h"

//Preferences preferences;

//#include <Adafruit_GFX.h>
// For bitmap encoding: use Image2lcd, 16bit true colour, MSB First, RGB565, don't include head data, be sure to set max image size, save as .h file.


TFT_eSPI tft = TFT_eSPI(); // Constructer
//Body of Code Displaying Data. Starting at Y45
TFT_eSprite sprite = TFT_eSprite(&tft); //sprite Image to be diplsayed
TFT_eSprite startup = TFT_eSprite(&tft); //sprite Image to be diplsayed
//TFT_eSprite testPush = TFT_eSprite(&tft); //sprite Image to be diplsayed
//Create headder above Sprite Body.
TFT_eSprite header = TFT_eSprite(&tft); //Top Left Starting at 0,0 Max X 580, Y 40
TFT_eSprite footer = TFT_eSprite(&tft); //Bottom Left Starting at 0,140 Max X 580, Y 180
//TFT_eSprite slider = TFT_eSprite(&tft);// Right Slider 60wide Starting at 520X Full Height
TFT_eSprite brightnessBtn = TFT_eSprite(&tft);// Far Right Brightness Button 60 wide Starting at 580X Full Height
//Create
uint8_t ALS_ADDRESS = 0x3B;
uint8_t read_touchpad_cmd[11] = {0xb5, 0xab, 0xa5, 0x5a, 0x0, 0x0, 0x0, 0x8};
int tx = 0;
int ty = 0;
int touchX = 0;
int touchY = 0;
int touchType = 0;
bool touch_held = false;
#define time_out_reset 30000
int touch_timeout = time_out_reset;

// Backlight brightness levels (Night / Day)
// TODO: Replace/override with Audi LIN-bus or CAN-bus dimmer value
const uint8_t BL_LEVELS[] = {11, 255};
const int BL_NUM_LEVELS = 2;
int blLevel = 1; // Start at Day / High (255)
int bl = BL_LEVELS[1];

// E85 Sensor & Display State
const int tempScale = 257; // Upper limit in °F
const int PIN8 = 8;
float Temperature;
float ethanol;
int nEthanol;
int nTemperature;
String ethanolDisplay = "null";
String TemperatureDisplay = "null";
int64_t curTime;
int64_t prevTime;



//declare inturrupts
void ICACHE_RAM_ATTR falling();
void ICACHE_RAM_ATTR rising();
// global variables
volatile int64_t pulse_width = 0;
volatile int64_t prev_time = 0;
volatile int64_t pulse_time = 0;

void drawAll() {
  drawHeader();
  draw();
  drawBrightness();
  drawFooter();
}
void drawHeader() {
  header.fillSprite(TFT_BLACK);
  header.loadFont(Hemi30);
  header.setTextColor(TFT_WHITE, TFT_BLACK);

  header.drawString("Ethanol Content", 0, 5);
  header.drawString("Fuel Temperature", 280, 5);
  header.unloadFont();

  lcd_PushColors_rotated_90(0, 0, 580, 40, (uint16_t*)header.getPointer()); //Set X position at 0, Y at 0, Set size x 580, y40

}
void drawFooter() {

  footer.fillSprite(TFT_BLACK);
  footer.setTextDatum(0);
  footer.loadFont(Hemi30);
  footer.setTextColor(TFT_WHITE, TFT_BLACK);

  int barWidth = 240;
  int barWidth2 = 240;
  footer.drawRoundRect(2, 2, barWidth, 36, 4, TFT_WHITE);
  footer.drawRoundRect(282, 2, barWidth2, 36, 4, TFT_WHITE);

  int bar = constrain(map(nEthanol, 0, 85, 0, (barWidth - 10)), 0, (barWidth - 10));
  int bar2 = constrain(map(nTemperature, -40, tempScale, 0, (barWidth2 - 10)), 0, (barWidth2 - 10));

  switch (nEthanol) {
    case 0 ... 20:
      footer.fillRectHGradient(5, 5, bar, 30, TFT_BLACK, TFT_WHITE);
      break;
    case 21 ... 59:
      footer.fillRectHGradient(5, 5, bar, 30, TFT_BLACK, TFT_RED);
      break;
    case 60 ... 100:
      footer.fillRectHGradient(5, 5, bar, 30, TFT_BLACK, TFT_GREEN);
      break;
    default:
      footer.fillRectHGradient(5, 5, bar, 30, TFT_BLACK, TFT_PURPLE);
      break;
  }

  // Ethanol bar 1/4, 1/2, 3/4 tick marks
  footer.drawFastVLine((2 + (barWidth / 2)), 10, 20, TFT_WHITE);
  footer.drawFastVLine((2 + ((barWidth / 4) * 1)), 10, 20, TFT_WHITE);
  footer.drawFastVLine((2 + ((barWidth / 4) * 3)), 10, 20, TFT_WHITE);

  switch (nTemperature) {
    case -40 ... 32:
      footer.fillRectHGradient(285, 5, bar2, 30, TFT_BLACK, TFT_BLUE);
      break;
    case 33 ... 150:
      footer.fillRectHGradient(285, 5, bar2, 30, TFT_BLACK, TFT_GREEN);
      break;
    case 151 ... 257:
      footer.fillRectHGradient(285, 5, bar2, 30, TFT_BLACK, TFT_RED);
      break;
    default:
      footer.fillRectHGradient(285, 5, bar2, 30, TFT_BLACK, TFT_WHITE);
      break;
  }

  // Fuel temp bar 1/4, 1/2, 3/4 tick marks
  footer.drawFastVLine((282 + (barWidth2 / 2)), 10, 20, TFT_WHITE);
  footer.drawFastVLine((282 + ((barWidth2 / 4) * 1)), 10, 20, TFT_WHITE);
  footer.drawFastVLine((282 + ((barWidth2 / 4) * 3)), 10, 20, TFT_WHITE);

  footer.unloadFont();
  lcd_PushColors_rotated_90(0, 140, 580, 40, (uint16_t*)footer.getPointer()); //Set X position at 0, Y at 140, Set size x 580, y40

}
void drawBrightness()
{
  brightnessBtn.fillSprite(TFT_BLACK);

  // Outer sun-ray tick ring centered in the 60x180 strip
  for (int i = 0; i < 10; i++) {
    brightnessBtn.drawSmoothArc(30, 90, 27, 22, (36 * i), ((i + 1) * 36) - 33, TFT_WHITE, TFT_BLACK);
  }

  // Ring outline
  brightnessBtn.drawSmoothCircle(30, 90, 17, TFT_WHITE, TFT_BLACK);

  // Fill level indicator: Night/Low (half), Day/High (full)
  if (blLevel == 0) {
    brightnessBtn.drawSmoothArc(30, 90, 14, 0, 0, 180, TFT_WHITE, TFT_BLACK);
  }
  else {
    brightnessBtn.fillCircle(30, 90, 14, TFT_WHITE);
  }

  lcd_PushColors_rotated_90(580, 0, 60, 180, (uint16_t*)brightnessBtn.getPointer());
}


void drawSplash()
{
  startup.fillSprite(TFT_BLACK);

  //startup.pushImage(0, 0, 618, 110, _034motor);
  startup.pushImage(0, 0, 640, 180, AudiSport);

  lcd_PushColors_rotated_90(0, 0, 640, 180, (uint16_t*)startup.getPointer()); //Set X position at 0, Y at 0, Set size x 640, y180
  delay(5000);
}
void draw()
{
  sprite.fillSprite(TFT_BLACK);

  // Ethanol content readout
  sprite.setTextDatum(0);
  sprite.loadFont(Hemi90);

  switch (nEthanol) {
    case 0 ... 20:
      sprite.setTextColor(TFT_WHITE, TFT_BLACK);
      ethanolDisplay = "E" + String(nEthanol) + "%";
      break;
    case 21 ... 59:
      sprite.setTextColor(TFT_RED, TFT_BLACK);
      ethanolDisplay = "E" + String(nEthanol) + "%";
      break;
    case 60 ... 100:
      sprite.setTextColor(TFT_GREEN, TFT_BLACK);
      ethanolDisplay = "E" + String(nEthanol) + "%";
      break;
    case 101 ... 150: // 180-190 Hz indicates contaminated fuel
      if (curTime >= 10000000) {
        sprite.setTextColor(TFT_PURPLE, TFT_BLACK);
        ethanolDisplay = "E BAD";
      }
      else {
        sprite.setTextColor(TFT_WHITE, TFT_BLACK);
        ethanolDisplay = "eINIT";
      }
      break;
    default: // Anything over 200Hz [150%] is invalid
      sprite.setTextColor(TFT_BLUE, TFT_BLACK);
      ethanolDisplay = "invld";
      break;
  }
  sprite.drawString(ethanolDisplay, 0, 10);

  // Fuel temperature readout (°F)
  TemperatureDisplay = String(nTemperature) + "°" + "F";
  switch (nTemperature) {
    case -40 ... 32:
      sprite.setTextColor(TFT_BLUE, TFT_BLACK);
      break;
    case 33 ... 150:
      sprite.setTextColor(TFT_GREEN, TFT_BLACK);
      break;
    case 151 ... 257:
      sprite.setTextColor(TFT_RED, TFT_BLACK);
      break;
    default:
      sprite.setTextColor(TFT_WHITE, TFT_BLACK);
      break;
  }
  sprite.drawString(TemperatureDisplay, 280, 10);
  sprite.unloadFont();

  lcd_PushColors_rotated_90(0, 40, 580, 100, (uint16_t*)sprite.getPointer()); //Set X position at 0, Y at 40, Set size x 580, y100

}

void setup() {  
 // preferences.begin("mySettings", false);

 // doesExist = preferences.isKey("unitC");
 // doesExist2 = preferences.isKey("settings");
 // if (doesExist == true) preferences.getBool("unitC",unitC);
 /// if (doesExist2 == true) preferences.getBool("settings",bsettings2);
 // preferences.end();
  pinMode(PIN8, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN8), &falling, FALLING);  // when PIN goes LOW, call falling()

  pinMode(TOUCH_INT, INPUT_PULLUP);
  startup.createSprite(640, 180);    // full screen landscape sprite in psram Width then Height. Area where sprite can be created.
  startup.setSwapBytes(1);



  sprite.createSprite(580, 100);    // full screen landscape sprite in psram Width then Height. Area where sprite can be created.
  sprite.setSwapBytes(1);
  // slider.createSprite(60, 180);
  // slider.setSwapBytes(1);
  brightnessBtn.createSprite(60, 180);
  brightnessBtn.setSwapBytes(1);
  footer.createSprite(580, 40);
  footer.setSwapBytes(1);
  header.createSprite(580, 40);
  header.setSwapBytes(1);

  // initialize full brightness (Day).
  analogWriteResolution(8);
  blLevel = 1;
  bl = BL_LEVELS[blLevel];
  analogWrite(TFT_BL, bl);
  //ini touch screen
  pinMode(TOUCH_RES, OUTPUT);
  digitalWrite(TOUCH_RES, HIGH); delay(2);
  digitalWrite(TOUCH_RES, LOW); delay(10);
  digitalWrite(TOUCH_RES, HIGH); delay(2);
  Wire.begin(TOUCH_IICSDA, TOUCH_IICSCL);

  //init display
  axs15231_init();
  drawSplash();
  prevTime = esp_timer_get_time();
  curTime = esp_timer_get_time();
  drawAll();
}

void IRAM_ATTR rising() {
  attachInterrupt(digitalPinToInterrupt(PIN8), &falling, FALLING);  // when PIN goes HIGH, call rising()
  pulse_width = esp_timer_get_time() - prev_time;
}
void IRAM_ATTR falling() {
  pulse_time =  esp_timer_get_time() - prev_time;
  prev_time = esp_timer_get_time() ;
  attachInterrupt(digitalPinToInterrupt(PIN8), &rising, RISING);  // when PIN goes HIGH, call rising()
}



void getTouch()
{

  uint8_t buff[20] = {0};               // Initialize buffer to store data received from the touch sensor
  Wire.beginTransmission(ALS_ADDRESS);  // Begin I2C transmission to the touch sensor at ALS_ADDRESS
  Wire.write(read_touchpad_cmd, 8);     // Send command to read touchpad data
  Wire.endTransmission();               // End transmission
  Wire.requestFrom(ALS_ADDRESS, 8);     // Request data from touch sensor
  while (!Wire.available());            // Wait until data is available
  Wire.readBytes(buff, 8);              // Read 8 bytes of data into the buffer

  // Variables to store touch point coordinates and gesture type
  int pointX = -1;
  int pointY = -1;
  int type = 0;

  type = AXS_GET_GESTURE_TYPE(buff);    // Extract gesture type from buffer
  touchType = type;
  pointX = AXS_GET_POINT_X(buff, 0);   // Extract X and Y coordinates of touch point
  pointY = AXS_GET_POINT_Y(buff, 0);

  if (pointX > 640) pointX = 640;   // Limit X and Y coordinates to screen dimensions
  if (pointY > 180) pointY = 180;


  tx = constrain(map(pointX, 627, 10, 0, 640), 0, 640); // Map X and Y coordinates to screen dimensions
  ty = constrain(map(pointY, 180, 0, 0, 180), 0, 180);
  touchX = tx;
  touchY = ty;

}

void loop() {
  if (digitalRead(TOUCH_INT) == 0)
  {
    if (!touch_held)
    {
      getTouch();
      // Right-hand strip (x >= 560 gives a generous tap target while driving)
      if (touchX >= 560)
      {
        blLevel = (blLevel + 1) % BL_NUM_LEVELS;
        bl = BL_LEVELS[blLevel];
        analogWriteResolution(8);
        analogWrite(TFT_BL, bl);
        drawBrightness();
      }
      touchX = 0;
      touchY = 0;
      touch_held = true;
    }
    touch_timeout = time_out_reset;
  }
  else
  {
    if (touch_timeout > 0)
    {
      touch_timeout--;
      if (touch_timeout == 0)
      {
        touch_held = false;
        touch_timeout = time_out_reset;
      }
    }
  }

  // Map temp value from pulse_width. 1ms - 5ms = -40 to 257°F
  Temperature = map(pulse_width, 1000, 5000, -40, tempScale);
  nTemperature = round(Temperature);

  // Calc pulses per second, subtract 50 (50Hz = 0% Ethanol, 150Hz = 100% Ethanol)
  if (pulse_time != 0) ethanol = ((1000000 / pulse_time) - 50);
  nEthanol = round(ethanol);

  // Get current time
  curTime = esp_timer_get_time();
  // Redraw screen every 2 seconds
  if (curTime >= (prevTime + 2000000)) {
    prevTime = curTime;
    drawAll();
  }

}
