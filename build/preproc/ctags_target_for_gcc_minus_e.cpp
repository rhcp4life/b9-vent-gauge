# 1 "C:\\Users\\Austen\\Documents\\REPO\\LilygoS3LongDisplayE85Gauge\\E85Gaugev2\\E85Gaugev2.ino"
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
# 38 "C:\\Users\\Austen\\Documents\\REPO\\LilygoS3LongDisplayE85Gauge\\E85Gaugev2\\E85Gaugev2.ino"
# 39 "C:\\Users\\Austen\\Documents\\REPO\\LilygoS3LongDisplayE85Gauge\\E85Gaugev2\\E85Gaugev2.ino" 2
# 40 "C:\\Users\\Austen\\Documents\\REPO\\LilygoS3LongDisplayE85Gauge\\E85Gaugev2\\E85Gaugev2.ino" 2
# 41 "C:\\Users\\Austen\\Documents\\REPO\\LilygoS3LongDisplayE85Gauge\\E85Gaugev2\\E85Gaugev2.ino" 2

//#include "fontM.h"
//#include "fontH.h"
//#include "fontS.h"
//#include "fontT.h"
//#include "yt.h"
# 48 "C:\\Users\\Austen\\Documents\\REPO\\LilygoS3LongDisplayE85Gauge\\E85Gaugev2\\E85Gaugev2.ino" 2
# 49 "C:\\Users\\Austen\\Documents\\REPO\\LilygoS3LongDisplayE85Gauge\\E85Gaugev2\\E85Gaugev2.ino" 2
# 50 "C:\\Users\\Austen\\Documents\\REPO\\LilygoS3LongDisplayE85Gauge\\E85Gaugev2\\E85Gaugev2.ino" 2
# 51 "C:\\Users\\Austen\\Documents\\REPO\\LilygoS3LongDisplayE85Gauge\\E85Gaugev2\\E85Gaugev2.ino" 2
# 52 "C:\\Users\\Austen\\Documents\\REPO\\LilygoS3LongDisplayE85Gauge\\E85Gaugev2\\E85Gaugev2.ino" 2
# 53 "C:\\Users\\Austen\\Documents\\REPO\\LilygoS3LongDisplayE85Gauge\\E85Gaugev2\\E85Gaugev2.ino" 2

Preferences preferences;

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

int touch_timeout = 30000;

//Austen Code

bool unitC = false;
bool bsettings2 = false;
int tempScale = 257;
int PIN8 = 8;
float tempature;
float ethanol;
int nEthanol;
String ethanolDisplay = "null";
String tempatureDisplay = "null";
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
void falling();
void rising();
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
  header.fillSprite(0x0000 /*   0,   0,   0 */);
  //header.loadFont(fontM);
  header.loadFont(Hemi30);
  //add switch for custom colors.
  header.setTextColor(0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);

  switch (screenNum) {
    case 0:
      xDisp = ("Ethanol Content");
      xDisp2 = ("Fuel Temp");
      break;
    case 1:
      xDisp = (" SETTINGS    ");
      xDisp2 = ("");
      //headerRight = "Back";
      break;
    default:
      screenNum = 0;
      break;
  }
  header.drawString((xDisp), 0, 5);
  header.drawString((xDisp2), 0, 280);
  //header.drawString((headerRight), 480, 5);
  header.unloadFont();

  lcd_PushColors_rotated_90(0, 0, 580, 40, (uint16_t*)header.getPointer()); //Set X position at 0, Y at 0, Set size x 580, y40

}
void drawFooter() {

  footer.fillSprite(0x0000 /*   0,   0,   0 */);
  footer.setTextDatum(0);
  footer.loadFont(Hemi30);
  //footer.loadFont(fontM);
  //add switch for custom colors.
  footer.setTextColor(0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);

  switch (screenNum) {
    case 0:
      {
        //ptDisp = "AUDI B9 S5    Austen Naeve";
        //pwDisp = "";
        int barWidth = 230;
        int barWidth2 = 230;
        footer.drawRoundRect(2, 2, barWidth, 36, 4, 0xFFFF /* 255, 255, 255 */);
        footer.drawRoundRect(282, 2, barWidth2, 36, 4, 0xFFFF /* 255, 255, 255 */);
        //int bar = map(nEthanol,0,85,0,(barWidth-10));
        int test = 63;
        int test2 = 153;
        int bar = map(test, 0, 85, 0, (barWidth - 10));
        int bar2 = map(test2, -40, 257, 0, (barWidth2 - 10));
        footer.fillRoundRect(5, 5, bar, 30, 4, 0x07E0 /*   0, 255,   0 */);
        footer.fillRoundRect(285, 5, bar2, 30, 4, 0x001F /*   0,   0, 255 */);
        //footer.fillRectHGradient(5,5,bar,30,TFT_BLACK,TFT_GREEN);
        //sBL = "";
        //footer.drawString((ptDisp + pwDisp), 0, 5);
        //footer.unloadFont();


        break;
      }
    case 1:
      ptDisp = ("PT: " + String(pulse_time) + "  ");
      pwDisp = ("PW: " + String(pulse_width));
      //sBL = ("Light");
      footer.drawString((ptDisp + pwDisp), 0, 5);
      footer.unloadFont();

      break;
    default:
      screenNum = 0;
      break;
  }


  lcd_PushColors_rotated_90(0, 140, 580, 40, (uint16_t*)footer.getPointer()); //Set X position at 0, Y at 140, Set size x 580, y40

}
void drawSettings()
{
  settings.fillSprite(0x0000 /*   0,   0,   0 */);
  //Create vertical slider bar for backlight control.

  settings.drawRoundRect(5, 5, 50, 50, 5, 0xFFFF /* 255, 255, 255 */);
  settings.drawRoundRect(5, 65, 50, 50, 5, 0xFFFF /* 255, 255, 255 */);
  settings.drawRoundRect(5, 125, 50, 50, 5, 0xFFFF /* 255, 255, 255 */);

  settings.setTextDatum(4);
  //settings.loadFont(fontT);
  settings.loadFont(Hemi30);
  settings.setTextColor(0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
  //settings.drawString(">", 30, 31);
  settings.drawString("+", 30, 31);

  // settings.drawString("<", 30, 151);
  settings.drawString("-", 30, 151);
  settings.unloadFont();

  settings.setTextDatum(4);
  //settings.loadFont(fontT);
  settings.loadFont(Hemi30);
  settings.setTextColor(0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
  settings.drawString(String(screenNum), 30, 91);
  settings.unloadFont();

  if (touchX > 580) { // Top Right Arrow Selected
    if (touchY > 1 and touchY < 60) {
      screenNum++;
      delay(500);
    }
    else if (touchY > 61 and touchY < 120) {
      if (configMenu == 0) {
        configMenu = 1;
        delay(500);
      }
      else if (configMenu == 1) {
        configMenu = 0;
        delay(500);
      }
    }
    else if (touchY > 121 and touchY < 180) {
      if (screenNum > 0) {
        screenNum--;
      }
      else {
        screenNum = 1;
      }
      delay(500);
    }
  }

  touchX = 0;
  touchY = 0;

  lcd_PushColors_rotated_90(580, 0, 60, 180, (uint16_t*)settings.getPointer());

}

//remove slider and place brightness code into Settings
/*void drawSlider()

  {

  slider.fillSprite(TFT_BLACK);

  //Create vertical slider bar for backlight control.

  slider.fillRoundRect(15, 30, 10, 120, 4, TFT_WHITE);

  if (touchX > 520 and touchX < 580) {

    bl = map(touchY, 5, 175, 255, 2 ); //map touch position to backlight value.

    analogWriteResolution(8);

    analogWrite(TFT_BL, bl);

    slider.fillCircle(20, map(touchY, 0, 180, 10, 170), 16, TFT_BLUE);

    slider.fillCircle(20, map(touchY, 0, 180, 10, 170), 12, TFT_WHITE);

    blLastY = touchY;

  }

  else {



    slider.fillCircle(20, map(blLastY, 0, 180, 10, 170), 16, TFT_BLUE);

    slider.fillCircle(20, map(blLastY, 0, 180, 10, 170), 12, TFT_WHITE);



  }

  lcd_PushColors_rotated_90(520, 0, 60, 180, (uint16_t*)slider.getPointer());



  }

*/
# 309 "C:\\Users\\Austen\\Documents\\REPO\\LilygoS3LongDisplayE85Gauge\\E85Gaugev2\\E85Gaugev2.ino"
void drawAudi()
{
  //for (int x=0; x < 640; x++) {

  startup.fillSprite(0x0000 /*   0,   0,   0 */);
  // testPush.fillSprite(TFT_BLACK);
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

  sprite.fillSprite(0x0000 /*   0,   0,   0 */);
  switch (screenNum) {
    case 0://////////////////////////////////////////////// Page 0 Ethanol Display
      //Code for emulating Ethanol content with slider
      // sprite.fillRoundRect(20, 30, 10, 120, 4, TFT_WHITE);
      // if X touch is less than 60 adjust the left slider based on touch position.
      // if (touchX < 60 and touchX > 1) {
      // nEthanol = map(touchY, 0, 180, 0, 180);
      //  sprite.fillCircle(25, map(touchY, 0, 180, 10, 170), 16, TFT_RED);
      //  sprite.fillCircle(25, map(touchY, 0, 180, 10, 170), 12, TFT_WHITE);
      //Sets last known left hand touch button.
      //  blLastY2 = touchY;
      //}
      // else { // keep slider circle at last know positon.
      //   sprite.fillCircle(25, map(blLastY2, 0, 180, 10, 170), 16, TFT_RED);
      //   sprite.fillCircle(25, map(blLastY2, 0, 180, 10, 170), 12, TFT_WHITE);

      //}

      //set alignment of text to top right.
      sprite.setTextDatum(0);
      sprite.loadFont(Hemi90);
      //sprite.loadFont(fontH);

      // Change color and text based on Ethanon Content.
      switch (nEthanol) {
        //switch (map(touchX,0,640,0,180)){
        case 0 ... 16:
          sprite.setTextColor(0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
          ethanolDisplay = "E" + String(nEthanol) + "%";
          break;
        case 17 ... 59:
          sprite.setTextColor(0xFFE0 /* 255, 255,   0 */, 0x0000 /*   0,   0,   0 */);
          ethanolDisplay = "E" + String(nEthanol) + "%";
          break;
        case 60 ... 100:
          sprite.setTextColor(0x03E0 /*   0, 128,   0 */, 0x0000 /*   0,   0,   0 */);
          ethanolDisplay = "E" + String(nEthanol) + "%";
          break;
        case 101 ... 150: // if ethanol conent sensor is reading 180-190 hz it means Ethanold is contaminated. after calcualtions that would read 130-140% ethanol.
          if (curTime >= 10000000) {
            sprite.setTextColor(0xF800 /* 255,   0,   0 */, 0x0000 /*   0,   0,   0 */);
            ethanolDisplay = "E BAD";
          }
          else {
            sprite.setTextColor(0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
            ethanolDisplay = "eINIT";
          }
          break;
        default: // Anything over 200hz[150%] would be invalid.
          sprite.setTextColor(0x001F /*   0,   0, 255 */, 0x0000 /*   0,   0,   0 */);
          ethanolDisplay = "invld";
          break;
      }
      sprite.drawString(ethanolDisplay, 0, 10);
      sprite.unloadFont();
      if (unitC == true) {
        tempatureDisplay = String((tempature), 0) + "°" + "C";
      }
      else {
        tempatureDisplay = String((tempature), 0) + "°" + "F";
      }
      sprite.setTextDatum(0);
      //sprite.loadFont(fontH);
      sprite.loadFont(Hemi90);
      sprite.setTextColor(0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
      sprite.drawString(tempatureDisplay, 280, 10);
      sprite.unloadFont();
      break;

    case 1://///////////////////////////////////////Page 1 Settings
      //10
      sprite.fillRectHGradient(250, 10, 100, 20, 0xFFFF /* 255, 255, 255 */, 0xF800 /* 255,   0,   0 */);
      sprite.fillRectHGradient(350, 10, 100, 20, 0xF800 /* 255,   0,   0 */, 0x0000 /*   0,   0,   0 */);
      //10
      sprite.fillRectHGradient(250, 40, 100, 20, 0xFFFF /* 255, 255, 255 */, 0x07E0 /*   0, 255,   0 */);
      sprite.fillRectHGradient(350, 40, 100, 20, 0x07E0 /*   0, 255,   0 */, 0x0000 /*   0,   0,   0 */);
      //10
      sprite.fillRectHGradient(250, 70, 100, 20, 0xFFFF /* 255, 255, 255 */, 0x001F /*   0,   0, 255 */);
      sprite.fillRectHGradient(350, 70, 100, 20, 0x001F /*   0,   0, 255 */, 0x0000 /*   0,   0,   0 */);
      //10
      sprite.setTextDatum(0);
      sprite.loadFont(Hemi30);
      //sprite.loadFont(fontM);
      sprite.setTextColor(0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
      sprite1 = ("Celsius");
      sprite.drawString((sprite1), 65, 10);
      sprite2 = ("Settings2");
      sprite.drawString((sprite2), 65, 59);
      sprite.unloadFont();
      sprite.drawRoundRect(2, 3, 45, 45, 7, 0xFFFF /* 255, 255, 255 */);// draw Checkbox 1
      sprite.drawRoundRect(2, 52, 45, 45, 7, 0xFFFF /* 255, 255, 255 */);//Draw checkbox 2
      if (unitC == true) { // if Checkbox for Unit Celsius is pressed.
        sprite.setTextDatum(4);
        //sprite.loadFont(fontT);
        sprite.loadFont(Hemi30);
        sprite.setTextColor(0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
        sprite.drawString((sprite0), 25, 30);
        sprite.unloadFont();
      }
      if (bsettings2 == true) {
        sprite.setTextDatum(4);
        //sprite.loadFont(fontT);
        sprite.loadFont(Hemi30);
        sprite.setTextColor(0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
        sprite.drawString((sprite0), 25, 79);
        sprite.unloadFont();
      }
      if (touchX > 2 and touchX < 200) {
        if (touchY > 42 and touchY < 87) { // check if check box Celsius has been pressed.
          if (unitC == true) {
            unitC = false;
            delay(200);
          }
          else {
            unitC = true;
            sprite.setTextDatum(4);
            //sprite.loadFont(fontT);
            sprite.loadFont(Hemi30);
            sprite.setTextColor(0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
            sprite.drawString((sprite0), 25, 30);
            sprite.unloadFont();
            delay(500);
          }
          touchY = 0;
          touchX = 0;
        }
        if (touchY > 91 and touchY < 136) { // check if check box Settings2  has been pressed.

          if (bsettings2 == true) {
            bsettings2 = false;
            delay(200);
          }
          else {
            bsettings2 = true;
            sprite.setTextDatum(4);
            //sprite.loadFont(fontT);
            sprite.loadFont(Hemi30);
            sprite.setTextColor(0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
            sprite.drawString((sprite0), 25, 79);
            sprite.unloadFont();
            delay(500);
          }
        }
      }
      // set bounding box for brightness display
      //sprite.drawSmoothCircle(520, 50, 48, TFT_WHITE, TFT_BLACK);
      sprite.drawSmoothCircle(520, 50, 25, 0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
      //draw center of circle with Backlight icon
      //sprite.fillCircle(520, 50, 18, TFT_WHITE);
      //sprite.pushImage(508, 38, 25, 25, brightness);
      //sprite.drawString(String(blIndicator), 520, 55);

      blIndicator = map(bl, 1, 255, 0, 2);

      //draw back drop of arc circles
      for (int i = 0; i < 10; i++) {
        sprite.drawSmoothArc(520, 50, 45, 32, (36 * i), ((i + 1) * 36) - 33, 0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
        //sprite.drawSmoothArc(520, 50, 40, 5, 0, 360, TFT_DARKGREY, TFT_BLACK);
      }
      for (int i = 0; i < blIndicator; i++) {
        sprite.drawSmoothArc(520, 50, 18, 0, (180 * i), ((i + 1) * 180) - 0, 0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
        // sprite.drawString(String(blIndicator),520,55);
        //sprite.drawSmoothArc(520, 50, 40, 25, 0, ((i + 1) * 36) - 0, TFT_WHITE, TFT_BLACK);
      }
      if ((touchX > 480 and touchX < 580) and (touchY > 41 and touchY < 139)) {
        if (bl >= 254) {
          bl = 11;
          sprite.fillCircle(520, 50, 21, 0x0000 /*   0,   0,   0 */);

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
        analogWrite(1, bl);
        for (int i = 0; i < blIndicator; i++) {
          sprite.drawSmoothArc(520, 50, 18, 0, (180 * i), ((i + 1) * 180) - 0, 0xFFFF /* 255, 255, 255 */, 0x0000 /*   0,   0,   0 */);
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
    default:
      screenNum = 0;
      break;
  }
  //sprite.pushImage(604,158,30,20,yt); // SENDS SPrite to LCD yt.h header image to send youtube logo
  lcd_PushColors_rotated_90(0, 40, 580, 100, (uint16_t*)sprite.getPointer()); //Set X position at 0, Y at 40, Set size x 580, y100

}

void setup() {
  preferences.begin("mySettings", false);

  pinMode(PIN8, 0x01);
  attachInterrupt((((PIN8)<48)?(PIN8):-1), &falling, 0x02); // when PIN goes LOW, call falling()

  pinMode(11, 0x05);
  startup.createSprite(640, 180); // full screen landscape sprite in psram Width then Height. Area where sprite can be created.
  startup.setSwapBytes(1);



  sprite.createSprite(580, 100); // full screen landscape sprite in psram Width then Height. Area where sprite can be created.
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
  analogWrite(1, bl);
  //ini touch screen
  pinMode(16, 0x03);
  digitalWrite(16, 0x1); delay(2);
  digitalWrite(16, 0x0); delay(10);
  digitalWrite(16, 0x1); delay(2);
  Wire.begin(15, 10);

  //init display
  axs15231_init();
  drawAudi();
  prevTime = esp_timer_get_time();
  curTime = esp_timer_get_time();
}

void __attribute__((section(".iram1" "." "28"))) rising() {
  attachInterrupt((((PIN8)<48)?(PIN8):-1), &falling, 0x02); // when PIN goes HIGH, call rising()
  pulse_width = esp_timer_get_time() - prev_time;
}
void __attribute__((section(".iram1" "." "29"))) falling() {
  pulse_time = esp_timer_get_time() - prev_time;
  prev_time = esp_timer_get_time() ;
  attachInterrupt((((PIN8)<48)?(PIN8):-1), &rising, 0x01); // when PIN goes HIGH, call rising()
}



void getTouch()
{

  uint8_t buff[20] = {0}; // Initialize buffer to store data received from the touch sensor
  Wire.beginTransmission(ALS_ADDRESS); // Begin I2C transmission to the touch sensor at ALS_ADDRESS
  Wire.write(read_touchpad_cmd, 8); // Send command to read touchpad data
  Wire.endTransmission(); // End transmission
  Wire.requestFrom(ALS_ADDRESS, 8); // Request data from touch sensor
  while (!Wire.available()); // Wait until data is available
  Wire.readBytes(buff, 8); // Read 8 bytes of data into the buffer

  // Variables to store touch point coordinates and gesture type
  int pointX = -1;
  int pointY = -1;
  int type = 0;

  type = buff[0]; // Extract gesture type from buffer
  touchType = type;
  pointX = (((uint16_t)(buff[6*0 +2] & 0x0F) <<8) + (uint16_t)buff[6*0 +3]); // Extract X and Y coordinates of touch point
  pointY = (((uint16_t)(buff[6*0 +4] & 0x0F) <<8) + (uint16_t)buff[6*0 +5]);

  if (pointX > 640) pointX = 640; // Limit X and Y coordinates to screen dimensions
  if (pointY > 180) pointY = 180;


  tx = map(pointX, 627, 10, 0, 640); // Map X and Y coordinates to screen dimensions
  ty = map(pointY, 180, 0, 0, 180);
  touchX = tx;
  touchY = ty;

}

void loop() {
  prevScreenNum = screenNum;
  if (digitalRead(11) == 0)
  {
    n++;
    getTouch();
    drawAll();
    touch_held = true;
    touch_timeout = 30000;
  }

  else
  {
    touch_timeout--;
    if (touch_timeout == 0)
    {
      touch_held = false;
      touch_timeout = 30000;
    }

  }
  // if pulling down from the top of the screen enable Config Menu
  if (((touchYbuff[0] + 40) < touchYbuff[1]) and (j == 2)) {
    configMenu = 1;
    j = 0;
    touchYbuff[0] = 0;
    touchYbuff[1] = 0;
  }
  else if ((touchYbuff[0] > (touchYbuff[1] + 40)) and (j == 2)) {
    configMenu = 0;
    j = 0;
    touchYbuff[0] = 0;
    touchYbuff[1] = 0;
  }
  else if (j == 2) { //reset buffer values if touch are too close.
    j = 0;
    touchYbuff[0] = 0;
    touchYbuff[1] = 0;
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
  tempature = map(pulse_width, 1000, 5000, -40, tempScale);
  //calc number of pulses per seconds, subtract 50, 50hz = 0% Ethanol, 150hz = 100% Ethanold
  if (pulse_time != 0)
    ethanol = ((1000000 / pulse_time) - 50);
  //Round value to reduce gitter ***** May need to add some filtering
  nEthanol = round(ethanol);
  //Get current time
  curTime = esp_timer_get_time();
  // Redraw screen every 2 seconds
  if (curTime >= (prevTime + 2000000)) {
    prevTime = curTime;
    drawAll();
  }

}
