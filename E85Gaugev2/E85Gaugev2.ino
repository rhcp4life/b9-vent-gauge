/*
  For Lilygo T-Display-S3-Long
  nikthefix - 20th Dec 2023
  Modified driver code and example sketch using TFT_eSPI in 'sprite only mode'

  Calculator GUI and implementation by Volos Projects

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
#include "fontM.h"
#include "fontH.h"
#include "fontS.h"
#include "fontT.h"
#include "yt.h"
#include "AudiFont.h"
#include "Arduino.h"
//#include "RealityFont90.h"
//#include "TekFont90.h"

//#include <Adafruit_GFX.h>
// For bitmap encoding: use Image2lcd, 16bit true colour, MSB First, RGB565, don't include head data, be sure to set max image size, save as .h file.


TFT_eSPI tft = TFT_eSPI(); // Constructer
TFT_eSprite sprite = TFT_eSprite(&tft); //sprite Image to be diplsayed
uint8_t ALS_ADDRESS = 0x3B;
uint8_t read_touchpad_cmd[11] = {0xb5, 0xab, 0xa5, 0x5a, 0x0, 0x0, 0x0, 0x8};
int tx = 0;
int ty = 0;
int k = 0;
int touchX = 0;
int touchY = 0;
int touchType = 0;
int touchXbuff[2];
int screenNum = 0;
int prevScreenNum = 0;
int blLastY = 30;
int blLastY2 = 30;
int cx = -1;
int cy = -1;
int xpos[4] = {4, 48, 92, 136};
int ypos[4] = {4, 48, 92, 136};
String btns[4][4] = {{"7", "8", "9", "/"}, {"4", "5", "6", "*"}, {"1", "2", "3", "-"}, {"0", ".", "=", "+"}};
String num = "";
int deb = 0;
int n = 0;
int operation = 0;
float numBuf = 0;
bool touch_held = false;
#define time_out_reset 30000
int touch_timeout = time_out_reset;

//Austen Code


int PIN8 = 8;
float tempatureF;
float ethanol;
int nEthanol;
String ethanolDisplay = "null";
String tempatureDisplay = "null";
String xDisp;
String yDisp;
String ptDisp;
String pwDisp;
int64_t curTime;
int64_t prevTime;
int bl;

//colors
unsigned short col1 = 0x39C7;
unsigned short col2 = 0x2945;
unsigned short col3 = TFT_ORANGE;
unsigned short col4 = TFT_SILVER;
unsigned short cls[4][4] = {{col1, col1, col1, col2}, {col1, col1, col1, col2}, {col1, col1, col1, col2}, {col1, col2, col2, col2}};
unsigned short tcls[4][4] = {{col4, col4, col4, col3}, {col4, col4, col4, col3}, {col4, col4, col4, col3}, {col4, col3, col3, col3}};

//declare inturrupts
void ICACHE_RAM_ATTR falling();
void ICACHE_RAM_ATTR rising();
// global variables
volatile int64_t pulse_width = 0;
volatile int64_t prev_time = 0;
volatile int64_t pulse_time = 0;

void barGraph(int start_X, int start_Y, int wide, int high, int signalIn, int signalMax) {
  int spacing;
  int barWidth;
  int barHeight;
  int signalScale;
  //set start location
  //set Height and Length of Graph
  //sprite.drawRoundRect(100, 5, 220, 40, 8, TFT_GREEN); // X, Y, W, H, Radius, Color
  sprite.drawRoundRect(start_X, start_Y, wide, high, (high / 20), TFT_GREEN);
  
/////////////////////////////////////////////////////////////
//Refactor this to be a 0-100 bar graph scaled per pixel 0-100. 
//each color line should be unique to create a rainbow. 


  //calcualte number of bars and width between
  //total width 240, / 12 = 20, 20/5 = 2 spacing
  barWidth = int(wide / 16) ;
  spacing = int(barWidth / 5);
  barHeight = int(high - (spacing * 2));
  signalScale = map(signalIn, 0, signalMax, 0, 9) ;
  if (signalScale > 9) {
    signalScale = 9;
  }
  for (int i = 0 ; i < signalScale ; i++) {
    if (i == 0) {
      sprite.fillRoundRect((start_X + (spacing)), (start_Y + (spacing )), barWidth, barHeight, (spacing ), TFT_GREEN);
    }
    else {
      sprite.fillRoundRect((start_X + spacing +(spacing * i)) + ( barWidth * i), (start_Y + (spacing )), barWidth, barHeight, (spacing ), TFT_GREEN);
    }
  }
}

void draw()
{

  sprite.fillSprite(TFT_BLACK);
  sprite.fillRoundRect(20, 30, 10, 120, 4, TFT_SILVER);
  // if X touch is less than 60 adjust the left slider based on touch position.
  if (touchX < 60 and touchX > 1) {
    nEthanol = map(touchY, 0, 180, 0, 180);
    sprite.fillCircle(25, map(touchY, 0, 180, 10, 170), 16, TFT_RED);
    sprite.fillCircle(25, map(touchY, 0, 180, 10, 170), 12, TFT_SILVER);
    //Sets last known left hand touch button.
    blLastY2 = touchY;
  }
  else { // keep slider circle at last know positon.
    sprite.fillCircle(25, map(blLastY2, 0, 180, 10, 170), 16, TFT_RED);
    sprite.fillCircle(25, map(blLastY2, 0, 180, 10, 170), 12, TFT_SILVER);

  }

  //set alignment of text to top right.
  sprite.setTextDatum(0);
  sprite.loadFont(fontH);

  switch (nEthanol) {
    //switch (map(touchX,0,640,0,180)){
    case 0 ... 16:
      sprite.setTextColor(TFT_SILVER, TFT_BLACK);
      ethanolDisplay = "E " + String(nEthanol) + "%";
      break;
    case 17 ... 59:
      sprite.setTextColor(TFT_YELLOW, TFT_BLACK);
      ethanolDisplay = "E " + String(nEthanol) + "%";
      break;
    case 60 ... 100:
      sprite.setTextColor(TFT_DARKGREEN, TFT_BLACK);
      ethanolDisplay = "E " + String(nEthanol) + "%";
      break;
    case 101 ... 150:
      if (curTime >= 10000000) {
        sprite.setTextColor(TFT_RED, TFT_BLACK);
        ethanolDisplay = "E BAD";
      }
      else {
        sprite.setTextColor(TFT_SILVER, TFT_BLACK);
        ethanolDisplay = "eINIT";
      }
      break;
    default:
      sprite.setTextColor(TFT_BLUE, TFT_BLACK);
      ethanolDisplay = "invld";
  }
  sprite.drawString(ethanolDisplay, 80, 45);
 // barGraph(80, 2, 220, 40, nEthanol, 100);///////////////////////////////////////////////////
  sprite.unloadFont();
  tempatureDisplay = String((tempatureF), 0) + "*" + "F";
  sprite.setTextDatum(0);
  sprite.loadFont(fontH);
  sprite.setTextColor(TFT_SILVER, TFT_BLACK);
  sprite.drawString(tempatureDisplay, 350, 45);

  sprite.unloadFont();

  sprite.loadFont(fontM);
  sprite.setTextColor(TFT_SILVER, TFT_BLACK);
  xDisp = ("      Ethanol Content                Fuel Temperature  ");
  //xDisp = ("Touch X: " + String(touchX) + "  ");
  //yDisp = ("Touch Y: " + String(touchY) + " " + "tHeld: " + touch_held);
   sprite.drawString((xDisp + yDisp), 50, 8);
  ptDisp = ("Screen Num: " + String(screenNum)) + "                AUDI B9 S5 ");// + String(touchXbuff[0]) + ", " + String(touchXbuff[1]));
  // ptDisp = ("Pulse Time: " + String(pulse_time) + "  ");
  // pwDisp = ("Pulse Width: " + String(pulse_width));// + "  " + "Backlight: " + bl);
  sprite.drawString((ptDisp + pwDisp), 80, 135);
  sprite.unloadFont();


  //sprite.loadFont(fontM);
  //sprite.setTextColor(TFT_BLACK,TFT_SILVER);
  sprite.fillRoundRect(600, 30, 10, 120, 4, TFT_SILVER);
  if (touchX > 600) {
    bl = map(touchY, 5, 180, 255, 5 );
    analogWriteResolution(8);
    analogWrite(TFT_BL, bl);
    sprite.fillCircle(605, map(touchY, 0, 180, 10, 170), 16, TFT_BLUE);
    sprite.fillCircle(605, map(touchY, 0, 180, 10, 170), 12, TFT_SILVER);
    blLastY = touchY;
  }
  else {

    sprite.fillCircle(605, map(blLastY, 0, 180, 10, 170), 16, TFT_BLUE);
    sprite.fillCircle(605, map(blLastY, 0, 180, 10, 170), 12, TFT_SILVER);

  }


  //sprite.drawString("+",610,30,1);
  // sprite.unloadFont();

  //sprite.pushImage(604,158,30,20,yt); // SENDS SPrite to LCD yt.h header image to send youtube logo
  lcd_PushColors_rotated_90(0, 0, 640, 180, (uint16_t*)sprite.getPointer());

}



void setup() {

  pinMode(PIN8, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN8), &falling, FALLING);  // when PIN goes LOW, call falling()

  pinMode(TOUCH_INT, INPUT_PULLUP);
  sprite.createSprite(640, 180);    // full screen landscape sprite in psram Width then Height. Area where sprite can be created.
  sprite.setSwapBytes(1);

  // comment out if using variable brightness
  //pinMode(TFT_BL, OUTPUT);
  //digitalWrite(TFT_BL, HIGH);


  // if using esp32 3.0.0-alpha3 then you can use the following 2 lines to adjust the backlight brightness
  //ledcAttach(TFT_BL, 10000, 8);// pin, pwm freq, resolution in bits
  //ledcWrite(TFT_BL, 30);// pin, pulse width (a.k.a brightness 0-255)
  //bl = map(touchX,0,640,1,255);
  analogWriteResolution(8);
  analogWrite(TFT_BL, 200);

  //ini touch screen
  pinMode(TOUCH_RES, OUTPUT);
  digitalWrite(TOUCH_RES, HIGH); delay(2);
  digitalWrite(TOUCH_RES, LOW); delay(10);
  digitalWrite(TOUCH_RES, HIGH); delay(2);
  Wire.begin(TOUCH_IICSDA, TOUCH_IICSCL);

  //init display
  axs15231_init();
  draw();
  prevTime = esp_timer_get_time();
  curTime = esp_timer_get_time();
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


  tx = map(pointX, 627, 10, 0, 640); // Map X and Y coordinates to screen dimensions
  ty = map(pointY, 180, 0, 0, 180);
  touchX = tx;
  touchY = ty;
  if (touch_held == true) { // return;       // Check if touch is already being held, if so then check for swipe direction
    switch (k) {
      case 0:
        touchXbuff[0] = touchX;
        k = 1;
        break;
      case 1:
        touchXbuff[1] = touchX;
        k = 2;
        break;
      case 2:

        break;
      default:
        k = 0;
        break;
    }
  }


  for (int i = 0; i < 4; i++)       // Determine which button (if any) is being touched. Uses 4x4 array with fixed positions to return i position for both column and row.
  { if (tx > xpos[i] && tx < xpos[i] + 44)
      cx = i;
    if (ty > ypos[i] && ty < ypos[i] + 44)
      cy = i;
  }

  if (tx >= 590 && tx <= 640 && ty >= 0 && ty <= 50) // Clear number buffer and operation if clear button is pressed
  {
    num = "";
    numBuf = 0;
    operation = 0;
    cx = -1;
    cy = -1;
  }
}

void loop() {
  prevScreenNum = screenNum;
  if (digitalRead(TOUCH_INT) == 0)
  {
    n++;
    getTouch();
    draw();
    touch_held = true;
    touch_timeout = time_out_reset;
  }

  else
  {
    touch_timeout--;
    if (touch_timeout == 0)
    {
      touch_held = false;
      touch_timeout = time_out_reset;
    }
    if (((touchXbuff[0] + 30) < touchXbuff[1]) and (k == 2)) {
      if (screenNum == 0) {
        screenNum = 5;
         delay(500);
      }
      else {
        screenNum--;
         delay(500);
      }
      k = 0;
      touchXbuff[0] = 0;
      touchXbuff[1] = 0;
    }
    else if ((touchXbuff[0] > (touchXbuff[1] + 30)) and (k == 2)) {
      if (screenNum == 5) {
        screenNum = 0;
        delay(500);
      }
      else {
        screenNum++;
         delay(500);
      }
      k = 0;
      touchXbuff[0] = 0;
      touchXbuff[1] = 0;
    }
    else if (k == 2) {
      k = 0;
      touchXbuff[0] = 0;
      touchXbuff[1] = 0;
    }
  }
  if (screenNum != prevScreenNum) {
    draw();
  }

  tempatureF = map(pulse_width, 1000, 5000, -40, 257);
  ethanol = ((1000000 / pulse_time) - 50);
  nEthanol = round(ethanol);
  curTime = esp_timer_get_time();
  if (curTime >= (prevTime + 2000000)) {
    prevTime = curTime;
    draw();
  }

}
