#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>
MCUFRIEND_kbv tft;
#include <TouchScreen.h>
const int XP = 8, XM = A2, YP = A3, YM = 9; //240x320 ID=0x9341
const int TS_LEFT = 125, TS_RT = 903, TS_TOP = 77, TS_BOT = 887;
TouchScreen ts = TouchScreen (XP, YP, XM, YM, 300);
TSPoint tp;
#define MINPRESSURE 200
#define MAXPRESSURE 1000
int BOXSIZE = 40;
int PENRADIUS = 1;
int ID, oldcolor, currentcolor;
void setup() {
  ID = tft.readID();
  tft.begin(ID);
  Serial.begin(9600);
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);
  tft.fillRect(0, 0, BOXSIZE, BOXSIZE, TFT_RED);
  tft.fillRect(BOXSIZE, 0, BOXSIZE, BOXSIZE, TFT_YELLOW);
  tft.fillRect(BOXSIZE * 2, 0, BOXSIZE, BOXSIZE, TFT_GREEN);
  tft.drawRect(0, 0, BOXSIZE, BOXSIZE, TFT_WHITE);
  currentcolor = TFT_RED;
}

void loop() {
  int xpos, ypos;
  tp = ts.getPoint();
  // Serial.println(tp.z);
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);
  if (tp.z > MINPRESSURE && tp.z < MAXPRESSURE) {
    xpos = map (tp.x, TS_LEFT, TS_RT, 0, tft.width());
    ypos = map (tp.y, TS_TOP, TS_BOT, 0, tft.height());
    Serial.print(xpos);
    Serial.print(" ");
    Serial.println(ypos);
    
}
