#include <GyverOLED.h>
#include <Adafruit_NeoPixel.h>

// ===== OLED CONFIG =====
#define RES 8
#define DC 6
#define CS 7
GyverOLED<SSH1106_128x64, OLED_BUFFER, OLED_SPI, CS, DC, RES> oled;

// ===== BUTTONS =====
#define BTN_UP A1
#define BTN_DOWN A2
#define BTN_FUNC A0

// ===== VIBRATION MOTOR =====
#define VIBR_MOT 9

// ===== NEOPIXEL STRIP =====
#define LED_PIN 5
#define LED_COUNT 100
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// ===== GLOBAL STATE =====
uint8_t rgb[3] = {0, 128, 0};  // R, G, B
uint8_t currentColor = 0;      // 0=R,1=G,2=B

// ===== TIMING =====
unsigned long lastFrame = 0;

// ===== BUTTON HANDLING =====
struct Button {
  uint8_t pin;
  bool lastState;
  unsigned long pressedAt;
  unsigned long nextRepeat;
  bool longActive;
  Button(uint8_t p) {
    pin = p;
    lastState = false;
    pressedAt = 0;
    nextRepeat = 0;
    longActive = false;
  }
};

Button btnUp(BTN_UP);
Button btnDown(BTN_DOWN);
Button btnFunc(BTN_FUNC);

// ===== VIBRATION CONTROL =====
bool vibrActive = false;
unsigned long vibrStart = 0;
const unsigned long VIBR_TIME = 15;

// ===== FUNCTION DECLARATIONS =====
void drawSplash();
void drawScreen();
void setStripColor();
void vibrate();
void handleButtons();

void setup() {
  pinMode(BTN_UP, INPUT);
  pinMode(BTN_DOWN, INPUT);
  pinMode(BTN_FUNC, INPUT);
  pinMode(VIBR_MOT, OUTPUT);

  oled.init();
  oled.clear();
  oled.update();

  strip.begin();
  strip.show();

  drawSplash();

  delay(2000);

  drawScreen();
}

// =======================================================
void loop() {
  handleButtons();

  // update vibration motor asynchronously
  if (vibrActive && millis() - vibrStart >= VIBR_TIME) {
    vibrActive = false;
    digitalWrite(VIBR_MOT, LOW);
  }

  // Update display at ~30 FPS
  if (millis() - lastFrame >= 33) {
    drawScreen();
    lastFrame = millis();
  }
}

// =======================================================
void handleButtons() {
  const unsigned long LONG_PRESS_TIME = 500;  // ms before auto-repeat starts
  const unsigned long REPEAT_INTERVAL = 100;  // ms between repeats

  auto readButton = [&](Button &btn) -> int {
    bool state = digitalRead(btn.pin);
    unsigned long now = millis();
    int event = 0;  // 0 = none, 1 = short, 2 = long repeat

    if (state && !btn.lastState) {  // pressed
      btn.pressedAt = now;
      btn.longActive = false;
      btn.nextRepeat = now + LONG_PRESS_TIME;
      vibrate();  // only on press
    }

    if (state && (now > btn.nextRepeat)) {
      btn.nextRepeat = now + REPEAT_INTERVAL;
      event = 2;  // long press step
      vibrate();  // on each repeat
      btn.longActive = true;
    }

    if (!state && btn.lastState) {  // released
      if (!btn.longActive && (now - btn.pressedAt) < LONG_PRESS_TIME) {
        event = 1;  // short press
      }
      btn.longActive = false;
    }

    btn.lastState = state;
    return event;
  };

  int evUp = readButton(btnUp);
  int evDown = readButton(btnDown);
  int evFunc = readButton(btnFunc);

  // ===== HANDLE UP/DOWN =====
  if (evUp == 1) {
    if (rgb[currentColor] < 255) rgb[currentColor]++;
  } else if (evUp == 2) {
    rgb[currentColor] = min(255, rgb[currentColor] + 16);
  }

  if (evDown == 1) {
    if (rgb[currentColor] > 0) rgb[currentColor]--;
  } else if (evDown == 2) {
    rgb[currentColor] = max(0, rgb[currentColor] - 16);
  }

  // ===== HANDLE FUNC =====
  if (evFunc == 1) {  // short press
    currentColor = (currentColor + 1) % 3;
    // vibrate();
  } else if (evFunc == 2) {
    // long press - reserved for future menu
  }

  setStripColor();
}

// =======================================================
void setStripColor() {
  for (int i = 0; i < LED_COUNT; i++) {
    strip.setPixelColor(i, strip.Color(rgb[0], rgb[1], rgb[2]));
  }
  strip.show();
}

// =======================================================
void drawScreen() {
  oled.clear();
  oled.setScale(2);

  oled.setCursorXY(10, 5);
  oled.print("R: "); oled.print(rgb[0]);
  if (currentColor == 0) oled.print(" <");

  oled.setCursorXY(10, 25);
  oled.print("G: "); oled.print(rgb[1]);
  if (currentColor == 1) oled.print(" <");

  oled.setCursorXY(10, 45);
  oled.print("B: "); oled.print(rgb[2]);
  if (currentColor == 2) oled.print(" <");

  oled.update();
}

void drawSplash(){
  oled.clear();

  oled.setScale(1);
  oled.setCursorXY(10, 0);
  oled.print("Designed by:");

  oled.setScale(2);
  oled.setCursorXY(10, 16);
  oled.print("xPiTi");

  oled.setScale(1);
  oled.setCursorXY(10, 40);
  oled.print("v0.1 (7/11/2025)");

  oled.setScale(1);
  oled.setCursorXY(10, 50);
  oled.print("github.com/xPiTi");

  oled.update();
}

// =======================================================
void vibrate() {
  vibrActive = true;
  vibrStart = millis();
  digitalWrite(VIBR_MOT, HIGH);
}
