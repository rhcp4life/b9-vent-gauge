#line 1 "C:\\Users\\Austen\\Documents\\REPO\\LilygoS3LongDisplayE85Gauge\\E85Gaugev2\\bargraph.h"
void barGraph(int start_X, int start_Y, int wide, int high, int signalIn, int signalMax, int signalMin) {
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
      sprite.fillRoundRect((start_X + spacing + (spacing * i)) + ( barWidth * i), (start_Y + (spacing )), barWidth, barHeight, (spacing ), TFT_GREEN);
    }
  }
}
