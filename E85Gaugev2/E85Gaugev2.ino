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
TFT_eSprite settings = TFT_eSprite(&tft);// Far Right Menu 60 wide Starting at 580X Full Height
//Create
uint8_t ALS_ADDRESS = 0x3B;
uint8_t read_touchpad_cmd[11] = {0xb5, 0xab, 0xa5, 0x5a, 0x0, 0x0, 0x0, 0x8};
int tx = 0;
int ty = 0;
int k = 0;
int j = 0;
int m = 0;
int touchX = 0;
int touchY = 0;
int touchType = 0;
int touchXbuff[2];
int touchYbuff[2];
int touchYbuff2[5];
int configMenu = 0;
int screenNum = 0;
int prevScreenNum = 0;
int blLastY = 30;
int blIndicator;
int blLastY2 = 30;
int cx = -1;
int cy = -1;
String num = "";
int deb = 0;
int n = 0;
int operation = 0;
float numBuf = 0;
bool touch_held = false;
#define time_out_reset 30000
int touch_timeout = time_out_reset;

//Austen Code

bool unitC;
bool bsettings2;
bool doesExist;
bool doesExist2;
int tempScale = 257;
int PIN8 = 8;
float Temperature;
float ethanol;
float scaledEthanol;
int nEthanol;
int nTemperature;
String ethanolDisplay = "null";
String TemperatureDisplay = "null";
String sprite0 = "X";
String sprite1;
String sprite2;
String sprite3;
String sprite4;
String tempString;
String headerRight;
String xDisp;
String xDisp2;
String yDisp;
String ptDisp;
String pwDisp;
String sBL;
int64_t curTime;
int64_t prevTime;
int bl;



//declare inturrupts
void ICACHE_RAM_ATTR falling();
void ICACHE_RAM_ATTR rising();
// global variables
volatile int64_t pulse_width = 0;
volatile int64_t prev_time = 0;
volatile int64_t pulse_time = 0;

void drawAll() {
  //drawSlider();
  drawHeader();
  draw();
  drawSettings();
  drawFooter();
}
void drawHeader() {
  header.fillSprite(TFT_BLACK);
  //header.loadFont(fontM);
  header.loadFont(Hemi30);
  //add switch for custom colors.
  header.setTextColor(TFT_WHITE, TFT_BLACK);

  switch (screenNum) {
    case 0:
      xDisp = ("Ethanol Content");
      xDisp2 = ("Fuel Temperature");
      break;
    case 1:
      xDisp = (" SETTINGS    " );
      xDisp2 = ("");
      //headerRight = "Back";
      break;
    case 2:
      xDisp = (" PlayGround    " );
      xDisp2 = (" by Austen Naeve");
      break;
    default:
      //screenNum = 0;
      break;
  }
  header.drawString((xDisp), 0, 5);
  header.drawString((xDisp2), 280, 5);
  //header.drawString((headerRight), 480, 5);
  header.unloadFont();

  lcd_PushColors_rotated_90(0, 0, 580, 40, (uint16_t*)header.getPointer()); //Set X position at 0, Y at 0, Set size x 580, y40

}
void drawFooter() {

  footer.fillSprite(TFT_BLACK);
  footer.setTextDatum(0);
  footer.loadFont(Hemi30);
  //footer.loadFont(fontM);
  //add switch for custom colors.
  footer.setTextColor(TFT_WHITE, TFT_BLACK);

  switch (screenNum) {
    case 0:
      {
        int barWidth = 240;
        int barWidth2 = 240;
        footer.drawRoundRect(2, 2, barWidth, 36, 4, TFT_WHITE);
        //footer.drawFastHLine(2,39,barWidth, TFT_WHITE);
        footer.drawRoundRect(282, 2, barWidth2, 36, 4, TFT_WHITE);
        //int test = 48;
        //int test2 = 123;
        int bar = map(nEthanol, 0, 85, 0, (barWidth - 10));
        int bar2 = map(nTemperature, -40, tempScale, 0, (barWidth2 - 10));
        //int bar = map(test, 0, 85, 0, (barWidth - 10));
        //int bar2 = map(test2, -40, tempScale, 0, (barWidth2 - 10));
        switch (nEthanol){
        //switch (bar){
        case 0 ... 20:
        footer.fillRectHGradient(5, 5, bar, 30,TFT_BLACK, TFT_WHITE);
        break;
        case 21 ... 59:
        footer.fillRectHGradient(5, 5, bar, 30,TFT_BLACK, TFT_RED);
        break;
        case 60 ... 100: 
        footer.fillRectHGradient(5, 5, bar, 30,TFT_BLACK, TFT_GREEN);
        break;
        default: 
        footer.fillRectHGradient(5, 5, bar, 30,TFT_BLACK, TFT_PURPLE);
        break;
        
        }
       
        //draw Halfway, start and end Tick mark
       // footer.drawWedgeLine((2+(barWidth/2)),2,(2+(barWidth/2)),40,1,2,TFT_WHITE);
       // footer.drawWedgeLine(2,2,2,40,1,2,TFT_WHITE);
       // footer.drawWedgeLine((2+barWidth),2,(2+barWidth),40,1,2,TFT_WHITE);
       footer.drawFastVLine((2+(barWidth/2)), 10, 20, TFT_WHITE);
       //footer.drawFastVLine(2, 10, 20, TFT_WHITE);
       //footer.drawFastVLine((2+barWidth), 10, 20, TFT_WHITE);
        // draw 1/4 and 3/4 Tick mark
       // footer.drawWedgeLine((2+((barWidth/4)*1)),20,(2+((barWidth/4)*1)),40,1,2,TFT_WHITE);
        //footer.drawWedgeLine((2+((barWidth/4)*3)),20,(2+((barWidth/4)*3)),40,1,2,TFT_WHITE);
        footer.drawFastVLine((2+((barWidth/4)*1)), 10, 20, TFT_WHITE);
        footer.drawFastVLine((2+((barWidth/4)*3)), 10, 20, TFT_WHITE);
        // draw 1/8 and 3/8, 5/8, 7/8 Tick mark
        //footer.drawFastVLine((2+((barWidth/8)*1)), 2, 36, TFT_WHITE);
       // footer.drawFastVLine((2+((barWidth/8)*3)), 2, 36, TFT_WHITE);
       // footer.drawFastVLine((2+((barWidth/8)*5)), 2, 36, TFT_WHITE);
        //footer.drawFastVLine((2+((barWidth/8)*7)), 2, 36, TFT_WHITE);
        //footer.drawWedgeLine((2+((barWidth/8)*1)),30,(2+((barWidth/8)*1)),40,1,2,TFT_WHITE);
        //footer.drawWedgeLine((2+((barWidth/8)*3)),30,(2+((barWidth/8)*3)),40,1,2,TFT_WHITE);
        //footer.drawWedgeLine((2+((barWidth/8)*5)),30,(2+((barWidth/8)*5)),40,1,2,TFT_WHITE);
        //footer.drawWedgeLine((2+((barWidth/8)*7)),30,(2+((barWidth/8)*7)),40,1,2,TFT_WHITE);
        
       switch (nTemperature){
       // switch (bar2){
          case -40 ... 32:
          footer.fillRectHGradient(285,5,bar2,30,TFT_BLACK,TFT_BLUE);
          break;
          case 33 ... 150:
          footer.fillRectHGradient(285,5,bar2,30,TFT_BLACK,TFT_GREEN);
          break;
          case 151 ... 257:
          footer.fillRectHGradient(285,5,bar2,30,TFT_BLACK,TFT_RED);
          break;
          default:
          footer.fillRectHGradient(285,5,bar2,30,TFT_BLACK,TFT_WHITE);
          break;
        }
        //draw Halfway Tick mark
        footer.drawFastVLine((282+(barWidth2/2)), 10, 20, TFT_WHITE);
        // draw 1/4 and 3/4 Tick mark
        footer.drawFastVLine((282+((barWidth2/4)*1)), 10, 20, TFT_WHITE);
        footer.drawFastVLine((282+((barWidth2/4)*3)), 10, 20, TFT_WHITE);
        break;
      }
    case 1:
      ptDisp = ("PT: " + String(pulse_time) + "  ");
      pwDisp = ("PW: " + String(pulse_width));
      //sBL = ("Light");
      footer.drawString((ptDisp + pwDisp), 0, 5);
      footer.unloadFont();

      break;
    case 2:
      ptDisp = ("key1: " + String(doesExist));
      pwDisp = ("   key2: " + String(doesExist2));
     footer.drawString((ptDisp + pwDisp), 0, 5);
      footer.unloadFont();
      break;
    default:
      //screenNum = 0;
      break;
  }


  lcd_PushColors_rotated_90(0, 140, 580, 40, (uint16_t*)footer.getPointer()); //Set X position at 0, Y at 140, Set size x 580, y40

}
void drawSettings()
{
  settings.fillSprite(TFT_BLACK);
  //create check boxes for Page Up, Page Number, and Page Down. 
  settings.drawRoundRect(5, 5, 50, 50, 5, TFT_WHITE);
  settings.drawRoundRect(5, 65, 50, 50, 5, TFT_WHITE);
  settings.drawRoundRect(5, 125, 50, 50, 5, TFT_WHITE);

  settings.setTextDatum(4);
  //settings.loadFont(fontT);
  settings.loadFont(Hemi30);
  settings.setTextColor(TFT_WHITE, TFT_BLACK);
  //settings.drawString(">", 30, 31);
  settings.drawString("+", 30, 31);

  // settings.drawString("<", 30, 151);
  settings.drawString("-", 30, 151);
  settings.unloadFont();

  settings.setTextDatum(4);
  //settings.loadFont(fontT);
  settings.loadFont(Hemi30);
  settings.setTextColor(TFT_WHITE, TFT_BLACK);
  settings.drawString(String(screenNum), 30, 91);
  settings.unloadFont();

  if (touchX > 580) { 
    if (touchY > 1 and touchY < 60) {// Top Right Arrow Selected (+)
      screenNum++;
      if (screenNum > 2) screenNum = 0; 
      delay(300);
    }
 
    else if (touchY > 121 and touchY < 180) { // Top Right Arrow Selected (-)
      if (screenNum > 0) {
        screenNum--;
      }
      else {
        screenNum = 2;
      }
      delay(300);
    }
  }

  touchX = 0;
  touchY = 0;

  lcd_PushColors_rotated_90(580, 0, 60, 180, (uint16_t*)settings.getPointer());

}


void drawSplash()
{
  //for (int x=0; x < 640; x++) {

  startup.fillSprite(TFT_BLACK);
  // testPush.fillSprite(TFT_BLACK);
  
  //startup.pushImage(0, 0, 618, 110, _034motor);
  startup.pushImage(0, 0, 640, 180, AudiSport);

  //test pushing sprite into another sprite.
  //Sets Black as transparent layer


  //tempString = "Created By Austen Naeve";
  //testPush.drawRightString(String(tempString), 0, 0, 6);
  //testPush.pushToSprite(&startup, x, 0, TFT_BLACK);
  //startup.pushSprite(0,0);
  lcd_PushColors_rotated_90(0, 0, 640, 180, (uint16_t*)startup.getPointer()); //Set X position at 0, Y at 0, Set size x 640, y180
  //  lcd_PushColors_rotated_90(120, 0, 640, 60, (uint16_t*)testPush.getPointer()); //Set X position at 0, Y at 0, Set size x 640, y180
  delay(2000);

  //}


}
void draw()
{

  sprite.fillSprite(TFT_BLACK);
  switch (screenNum) {
    case 0://////////////////////////////////////////////// Page 0 Ethanol Display
      //set alignment of text to top right.
      sprite.setTextDatum(0);
      sprite.loadFont(Hemi90);
      //sprite.loadFont(fontH);

      // Change color and text based on Ethanon Content.
      switch (nEthanol) {
        //switch (map(touchX,0,640,0,180)){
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
        case 101 ... 150: // if ethanol conent sensor is reading 180-190 hz it means Ethanold is contaminated. after calcualtions that would read 130-140% ethanol.
          if (curTime >= 10000000) {
            sprite.setTextColor(TFT_PURPLE, TFT_BLACK);
            ethanolDisplay = "E BAD";
          }
          else {
            sprite.setTextColor(TFT_WHITE, TFT_BLACK);
            ethanolDisplay = "eINIT";
          }
          break;
        default: // Anything over 200hz[150%] would be invalid.
          sprite.setTextColor(TFT_BLUE, TFT_BLACK);
          ethanolDisplay = "invld";
          break;
      }
      sprite.drawString(ethanolDisplay, 0, 10);
      sprite.unloadFont();
      if (unitC == true) {
        TemperatureDisplay = String((nTemperature)) + "°" + "C";
        sprite.setTextDatum(0);
        //sprite.loadFont(fontH);
        sprite.loadFont(Hemi90);
        sprite.setTextColor(TFT_WHITE, TFT_BLACK);
        sprite.drawString(TemperatureDisplay, 280, 10);
        sprite.unloadFont();
      }
      else {
        TemperatureDisplay = String((nTemperature)) + "°" + "F";
        switch (nTemperature) {
          case -40 ...32: 
            sprite.setTextDatum(0);
            //sprite.loadFont(fontH);
            sprite.loadFont(Hemi90);
            sprite.setTextColor(TFT_BLUE, TFT_BLACK);
            sprite.drawString(TemperatureDisplay, 280, 10);
            sprite.unloadFont();
            break;
          case 33 ... 150: 
            sprite.setTextDatum(0);
            //sprite.loadFont(fontH);
            sprite.loadFont(Hemi90);
            sprite.setTextColor(TFT_GREEN, TFT_BLACK);
            sprite.drawString(TemperatureDisplay, 280, 10);
            sprite.unloadFont();
            break;
          case 151 ... 257: 
            sprite.setTextDatum(0);
            //sprite.loadFont(fontH);
            sprite.loadFont(Hemi90);
            sprite.setTextColor(TFT_RED, TFT_BLACK);
            sprite.drawString(TemperatureDisplay, 280, 10);
            sprite.unloadFont();
            break;
          default:
            sprite.setTextDatum(0);
            //sprite.loadFont(fontH);
            sprite.loadFont(Hemi90);
            sprite.setTextColor(TFT_WHITE, TFT_BLACK);
            sprite.drawString(TemperatureDisplay, 280, 10);
            sprite.unloadFont();
            break;
        }
      
      
      }
      
      break;

    case 1://///////////////////////////////////////Page 1 Settings
      
      sprite.setTextDatum(0);
      sprite.loadFont(Hemi30);
      //sprite.loadFont(fontM);
      sprite.setTextColor(TFT_WHITE, TFT_BLACK);
      sprite1 = ("Celsius");
      sprite.drawString((sprite1), 65, 10);
      sprite2 = ("Scale Ethanol");
      sprite.drawString((sprite2), 65, 59);
      sprite.unloadFont();
      sprite.drawRoundRect(2, 3, 45, 45, 7, TFT_WHITE);// draw Checkbox 1
      sprite.drawRoundRect(2, 52, 45, 45, 7, TFT_WHITE);//Draw checkbox 2
      
      if (touchX > 2 and touchX < 200) {
        delay(250);
        if (touchY > 42 and touchY < 87) { // check if check box Celsius has been pressed.
          if (unitC == true) {
            unitC = false;
          }
          else {
            unitC = true;
          }
          touchY = 0;
          touchX = 0;
        }
        if (touchY > 91 and touchY < 136) { // check if check box Settings2  has been pressed.

          if (bsettings2 == true) {
            bsettings2 = false;
          }
          else {
            bsettings2 = true;
            sprite.unloadFont();
          }
        }
      }
     
      sprite.setTextDatum(4);
      sprite.loadFont(Hemi30);
      sprite.setTextColor(TFT_WHITE, TFT_BLACK);

      if (unitC == false) {
        sprite.drawString("", 25, 30);
        //delay(300);
      }
      else   {
        sprite.drawString((sprite0), 25, 30);
        //delay(300);
      }
     // preferences.begin("mySettings",false);
     // preferences.putBool("settings", bsettings2);
     // preferences.end();
       if (bsettings2 == false) {
        //preferences.begin("mySettings",false);
        //preferences.clear();
        //preferences.end();
        sprite.drawString("", 25, 79);
       // delay(300);
      }
      else {
       // preferences.begin("mySettings",false);
        //preferences.putBool("unitC", unitC);
       // preferences.end();
        sprite.drawString((sprite0), 25, 79);
       // delay(300);  
        }
      
      sprite.unloadFont();
      
      
      // set bounding box for brightness display
      //sprite.drawSmoothCircle(520, 50, 48, TFT_WHITE, TFT_BLACK);
      sprite.drawSmoothCircle(520, 50, 25, TFT_WHITE, TFT_BLACK);
      //draw center of circle with Backlight icon
      //sprite.fillCircle(520, 50, 18, TFT_WHITE);
      //sprite.pushImage(508, 38, 25, 25, brightness);
      //sprite.drawString(String(blIndicator), 520, 55);

      blIndicator = map(bl, 1, 255, 0, 2);

      //draw back drop of arc circles
      for (int i = 0; i < 10; i++) {
        sprite.drawSmoothArc(520, 50, 45, 32, (36 * i), ((i + 1) * 36) - 33, TFT_WHITE, TFT_BLACK);
        //sprite.drawSmoothArc(520, 50, 40, 5, 0, 360, TFT_DARKGREY, TFT_BLACK);
      }
      for (int i = 0; i < blIndicator; i++) {
        sprite.drawSmoothArc(520, 50, 18, 0, (180 * i), ((i + 1) * 180) - 0, TFT_WHITE, TFT_BLACK);
        // sprite.drawString(String(blIndicator),520,55);
        //sprite.drawSmoothArc(520, 50, 40, 25, 0, ((i + 1) * 36) - 0, TFT_WHITE, TFT_BLACK);
      }
      if ((touchX > 480 and touchX < 580) and (touchY > 41 and touchY < 139)) {
        if (bl >= 254) {
          bl = 11;
          sprite.fillCircle(520, 50, 21, TFT_BLACK);

          //for (int i = 0; i < 10; i++) {
          // sprite.drawSmoothArc(520, 50, 40, 25, (36 * i), ((i + 1) * 36) - 0, TFT_DARKGREY, TFT_BLACK);
          //sprite.drawSmoothArc(520, 50, 40, 5, 0, 360, TFT_DARKGREY, TFT_BLACK);
          // }
        }
        else {
          bl = bl + 122;
        }
        touchX = 0;
        touchY = 0;
        blIndicator = map(bl, 1, 255, 0, 2);
        //blIndicator = map(bl, 25, 250, 1, 10);
        analogWriteResolution(8);
        analogWrite(TFT_BL, bl);
        for (int i = 0; i < blIndicator; i++) {
          sprite.drawSmoothArc(520, 50, 18, 0, (180 * i), ((i + 1) * 180) - 0, TFT_WHITE, TFT_BLACK);
          // sprite.drawSmoothArc(520, 50, 40, 25, 0, ((i + 1) * 36) - 0, TFT_WHITE, TFT_BLACK);
          //sprite.setTextDatum(4);
          //sprite.loadFont(Hemi30);
          //sprite.setTextColor(TFT_WHITE, TFT_BLACK);
          //sprite.drawString(String(blIndicator), 520, 55);

        }

        delay (150);
        //draw back light of arc circles


      }

      break;

      case 2:
      //10
      sprite.fillRectHGradient(300, 10, 50, 20, TFT_WHITE, TFT_RED);
      sprite.fillRectHGradient(350, 10, 50, 20, TFT_RED, TFT_BLACK);
      //10
      sprite.fillRectHGradient(300, 40, 50, 20, TFT_WHITE, TFT_GREEN);
      sprite.fillRectHGradient(350, 40, 50, 20, TFT_GREEN, TFT_BLACK);
      //10
      sprite.fillRectHGradient(300, 70, 50, 20, TFT_WHITE, TFT_BLUE);
      sprite.fillRectHGradient(350, 70, 50, 20, TFT_BLUE, TFT_BLACK);
      //10
      break;
    default:
      //screenNum = 0;
      break;
  }
  //sprite.pushImage(604,158,30,20,yt); // SENDS SPrite to LCD yt.h header image to send youtube logo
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
  settings.createSprite(60, 180);
  settings.setSwapBytes(1);
  footer.createSprite(580, 40);
  footer.setSwapBytes(1);
  header.createSprite(580, 40);
  header.setSwapBytes(1);

  // initialize full brightness.
  analogWriteResolution(8);
  bl = 255;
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

}

void loop() {
  prevScreenNum = screenNum;
  if (digitalRead(TOUCH_INT) == 0)
  {
    n++;
    getTouch();
    drawAll();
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

  }
  

  //Check if New screen, then redraw
  if (screenNum != prevScreenNum) {
    drawAll();
  }
  //convert Temp data into C or F
  if (unitC == true) {
    tempScale = 125;//upper limit in C
  }
  else {
    tempScale = 257;//upper limit in F
  }
  //Mapp temp value from pulse_width. 1ms - 5ms = -40 to 125c, or -40 to 257f
  Temperature = map(pulse_width, 1000, 5000, -40, tempScale);
  nTemperature = round(Temperature);
  //calc number of pulses per seconds, subtract 50, 50hz = 0% Ethanol, 150hz = 100% Ethanold
  if (pulse_time != 0) ethanol = ((1000000 / pulse_time) - 50);
    // Scale Ethanol Content 3rd order poly 65:65, 68:70, 72:75, 75:80, 78:85, 80:90
    scaledEthanol = ((0.0001 * pow(ethanol,3)) - (.0095 * pow(ethanol,2)) + (1.2194 * ethanol) - 0.8264 );
    //Round value to reduce gitter ***** May need to add some filtering
    if (bsettings2 == true) nEthanol = round(scaledEthanol); 
    if (bsettings2 == false)  nEthanol = round(ethanol);
   
    //Get current time
    curTime = esp_timer_get_time();
    // Redraw screen every 2 seconds
  if (curTime >= (prevTime + 2000000)) {
    prevTime = curTime;
    drawAll();
  }

}
