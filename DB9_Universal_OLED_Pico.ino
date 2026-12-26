/*
 * DB9 Universal USB Adapter for Raspberry Pi Pico (RP2040)
 * Supports: Atari / Amiga (1 & 2 buttons), Amstrad CPC (2 buttons),
 *           Sega Master System, and Sega Mega Drive / Genesis (3 & 6 buttons).
 * Features: Auto-detection, manual mode switch button, real-time 128x64 OLED
 *           visualizer, and simultaneous X/Y axes + D-Pad (Hat Switch) USB HID output.
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Joystick.h>

// OLED 128x64 Display Configuration (I2C0 on GP0=SDA, GP1=SCL)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// GPIO Pin Definitions for DB9 Port and Mode Push Button
const uint8_t PIN_UP_Z      = 2;  // DB9 Pin 1
const uint8_t PIN_DOWN_Y    = 3;  // DB9 Pin 2
const uint8_t PIN_LEFT_X    = 5;  // DB9 Pin 3
const uint8_t PIN_RIGHT_M   = 4;  // DB9 Pin 4
const uint8_t PIN_B1_B_A    = 6;  // DB9 Pin 6
const uint8_t PIN_B2_C_ST   = 7;  // DB9 Pin 9
const uint8_t PIN_SELECT_P7 = 8;  // DB9 Pin 7 (MD Select / Amstrad Button 2)
const uint8_t PIN_MODE_BTN  = 14; // Momentary push button connected to GND

// Controller Input States
bool up = false, down = false, left = false, right = false;
bool btn1 = false, btn2 = false;
bool btnA = false, btnX = false, btnY = false, btnZ = false;
bool btnStart = false, btnMode = false;

// User-Selectable Operating Modes
enum UserSelection {
  SEL_AUTO,
  SEL_ATARI_AMIGA,
  SEL_AMSTRAD_CPC,
  SEL_MEGADRIVE_3B,
  SEL_MEGADRIVE_6B,
  SEL_COUNT
};

// Active Controller Protocols
enum ActiveMode {
  MODE_ATARI_AMIGA,
  MODE_AMSTRAD_CPC,
  MODE_MEGADRIVE_3B,
  MODE_MEGADRIVE_6B
};

UserSelection userSelection = SEL_AUTO;
ActiveMode activeMode = MODE_ATARI_AMIGA;
bool amstradLatched = false;

// Push Button Debouncing
bool lastBtnState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50; // 50 ms

// State Signature to Refresh OLED Only on Input Changes (Zero USB Latency)
uint32_t lastInputState = 0xFFFFFFFF;

void drawButtonBox(int x, int y, int w, int h, const char* label, bool pressed) {
  if (pressed) {
    display.fillRect(x, y, w, h, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
  } else {
    display.drawRect(x, y, w, h, SSD1306_WHITE);
    display.setTextColor(SSD1306_WHITE);
  }
  int textY = y + (h - 8) / 2;
  display.setCursor(x + 3, textY);
  display.print(label);
}

void updateOLED() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // --- HEADER (y = 0 to 12): [AUTO] or [MAN] + Detected Mode ---
  display.setCursor(0, 2);
  if (userSelection == SEL_AUTO) {
    display.print(F("[AUTO] "));
  } else {
    display.print(F("[MAN]  "));
  }

  switch (activeMode) {
    case MODE_ATARI_AMIGA:  display.print(F("ATARI / AMIGA")); break;
    case MODE_AMSTRAD_CPC:  display.print(F("AMSTRAD CPC"));   break;
    case MODE_MEGADRIVE_3B: display.print(F("MEGA DRIVE 3B")); break;
    case MODE_MEGADRIVE_6B: display.print(F("MEGA DRIVE 6B")); break;
  }
  display.drawLine(0, 13, 128, 13, SSD1306_WHITE);

  // --- LEFT SIDE: Graphical D-Pad ---
  if (up) display.fillRect(16, 20, 10, 11, SSD1306_WHITE);
  else    display.drawRect(16, 20, 10, 11, SSD1306_WHITE);

  if (down) display.fillRect(16, 45, 10, 11, SSD1306_WHITE);
  else      display.drawRect(16, 45, 10, 11, SSD1306_WHITE);

  if (left) display.fillRect(4, 33, 11, 10, SSD1306_WHITE);
  else      display.drawRect(4, 33, 11, 10, SSD1306_WHITE);

  if (right) display.fillRect(27, 33, 11, 10, SSD1306_WHITE);
  else       display.drawRect(27, 33, 11, 10, SSD1306_WHITE);

  display.fillRect(18, 35, 6, 6, SSD1306_WHITE);

  // --- RIGHT SIDE: Action Buttons ---
  if (activeMode == MODE_ATARI_AMIGA || activeMode == MODE_AMSTRAD_CPC) {
    drawButtonBox(46, 24, 37, 28, "BTN 1", btn1);
    drawButtonBox(88, 24, 37, 28, "BTN 2", btn2);
  } 
  else {
    if (activeMode == MODE_MEGADRIVE_6B) {
      drawButtonBox(44, 19, 14, 18, "X", btnX);
      drawButtonBox(60, 19, 14, 18, "Y", btnY);
      drawButtonBox(76, 19, 14, 18, "Z", btnZ);
      drawButtonBox(92, 19, 34, 18, "MODE", btnMode);
    }
    drawButtonBox(44, 41, 14, 18, "A", btnA);
    drawButtonBox(60, 41, 14, 18, "B", btn1);
    drawButtonBox(76, 41, 14, 18, "C", btn2);
    drawButtonBox(92, 41, 35, 18, "START", btnStart);
  }

  display.display();
}

void checkModeButton() {
  bool reading = digitalRead(PIN_MODE_BTN);

  if (reading != lastBtnState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    static bool buttonHandled = false;
    if (reading == LOW && !buttonHandled) {
      userSelection = (UserSelection)((userSelection + 1) % SEL_COUNT);
      amstradLatched = false;
      buttonHandled = true;
    } else if (reading == HIGH) {
      buttonHandled = false;
    }
  }
  lastBtnState = reading;
}

void readController() {
  up = down = left = right = false;
  btn1 = btn2 = btnA = btnX = btnY = btnZ = btnStart = btnMode = false;

  // === CASE 1: FORCED ATARI / AMIGA MODE ===
  if (userSelection == SEL_ATARI_AMIGA) {
    activeMode = MODE_ATARI_AMIGA;
    pinMode(PIN_SELECT_P7, INPUT_PULLUP);
    up    = !digitalRead(PIN_UP_Z);
    down  = !digitalRead(PIN_DOWN_Y);
    left  = !digitalRead(PIN_LEFT_X);
    right = !digitalRead(PIN_RIGHT_M);
    btn1  = !digitalRead(PIN_B1_B_A);
    btn2  = !digitalRead(PIN_B2_C_ST);
    return;
  }

  // === CASE 2: FORCED AMSTRAD CPC MODE ===
  if (userSelection == SEL_AMSTRAD_CPC) {
    activeMode = MODE_AMSTRAD_CPC;
    pinMode(PIN_SELECT_P7, INPUT_PULLUP);
    up    = !digitalRead(PIN_UP_Z);
    down  = !digitalRead(PIN_DOWN_Y);
    left  = !digitalRead(PIN_LEFT_X);
    right = !digitalRead(PIN_RIGHT_M);
    btn1  = !digitalRead(PIN_B2_C_ST);   // DB9 Pin 9 = Button 1
    btn2  = !digitalRead(PIN_SELECT_P7); // DB9 Pin 7 = Button 2
    return;
  }

  // === CASE 3: AUTO-DETECTION OR FORCED MEGA DRIVE MODE ===
  // Step 1: Read DB9 Pin 7 as input (Amstrad CPC Button 2)
  pinMode(PIN_SELECT_P7, INPUT_PULLUP);
  delayMicroseconds(5);
  bool pin7_pressed = !digitalRead(PIN_SELECT_P7);

  // Step 2: Drive SELECT LOW to detect Sega Mega Drive multiplexer
  pinMode(PIN_SELECT_P7, OUTPUT);
  digitalWrite(PIN_SELECT_P7, LOW);
  delayMicroseconds(10);

  bool c1_left  = !digitalRead(PIN_LEFT_X);
  bool c1_right = !digitalRead(PIN_RIGHT_M);
  bool c1_a     = !digitalRead(PIN_B1_B_A);
  bool c1_start = !digitalRead(PIN_B2_C_ST);

  // Step 3: Release SELECT back to INPUT_PULLUP (equivalent to SELECT HIGH)
  pinMode(PIN_SELECT_P7, INPUT_PULLUP);
  delayMicroseconds(10);

  up    = !digitalRead(PIN_UP_Z);
  down  = !digitalRead(PIN_DOWN_Y);
  left  = !digitalRead(PIN_LEFT_X);
  right = !digitalRead(PIN_RIGHT_M);
  bool pin6_pressed = !digitalRead(PIN_B1_B_A);
  bool pin9_pressed = !digitalRead(PIN_B2_C_ST);

  bool isMegaDrive = (userSelection == SEL_MEGADRIVE_3B || userSelection == SEL_MEGADRIVE_6B) ||
                     (userSelection == SEL_AUTO && c1_left && c1_right);

  if (isMegaDrive) {
    amstradLatched = false;
    btn1     = pin6_pressed; // Button B
    btn2     = pin9_pressed; // Button C
    btnA     = c1_a;         // Button A
    btnStart = c1_start;     // Button Start

    // Fast clock pulses to probe for 6-button controller
    pinMode(PIN_SELECT_P7, OUTPUT);
    digitalWrite(PIN_SELECT_P7, LOW);
    delayMicroseconds(10);
    digitalWrite(PIN_SELECT_P7, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_SELECT_P7, LOW);
    delayMicroseconds(10);

    bool has6Buttons = (!digitalRead(PIN_UP_Z) && !digitalRead(PIN_DOWN_Y));

    digitalWrite(PIN_SELECT_P7, HIGH);
    delayMicroseconds(10);

    if (userSelection == SEL_MEGADRIVE_6B || (userSelection == SEL_AUTO && has6Buttons)) {
      activeMode = MODE_MEGADRIVE_6B;
      btnZ    = !digitalRead(PIN_UP_Z);
      btnY    = !digitalRead(PIN_DOWN_Y);
      btnX    = !digitalRead(PIN_LEFT_X);
      btnMode = !digitalRead(PIN_RIGHT_M);
    } else {
      activeMode = MODE_MEGADRIVE_3B;
    }

    digitalWrite(PIN_SELECT_P7, LOW);
    delayMicroseconds(10);
    pinMode(PIN_SELECT_P7, INPUT_PULLUP);
  } 
  else {
    // Passive Joystick Mode (Atari / Amiga / Master System / Amstrad CPC)
    if (pin7_pressed) {
      amstradLatched = true;
    }

    if (amstradLatched) {
      activeMode = MODE_AMSTRAD_CPC;
      btn1 = pin9_pressed;
      btn2 = pin7_pressed;
    } else {
      activeMode = MODE_ATARI_AMIGA;
      btn1 = pin6_pressed;
      btn2 = pin9_pressed;
    }
  }
}

void setup() {
  pinMode(PIN_UP_Z,      INPUT_PULLUP);
  pinMode(PIN_DOWN_Y,    INPUT_PULLUP);
  pinMode(PIN_LEFT_X,    INPUT_PULLUP);
  pinMode(PIN_RIGHT_M,   INPUT_PULLUP);
  pinMode(PIN_B1_B_A,    INPUT_PULLUP);
  pinMode(PIN_B2_C_ST,   INPUT_PULLUP);
  pinMode(PIN_SELECT_P7, INPUT_PULLUP);
  pinMode(PIN_MODE_BTN,  INPUT_PULLUP);

  Wire.setSDA(0);
  Wire.setSCL(1);
  Wire.begin();
  Wire.setClock(400000);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  Joystick.useManualSend(true);
  Joystick.begin();
}

void loop() {
  checkModeButton();
  readController();

  // Compute bitmask signature to update OLED only when state changes
  uint32_t currentState = ((uint32_t)userSelection << 20) |
                          ((uint32_t)activeMode << 16) |
                          (up << 0) | (down << 1) | (left << 2) | (right << 3) |
                          (btn1 << 4) | (btn2 << 5) | (btnA << 6) | (btnX << 7) |
                          (btnY << 8) | (btnZ << 9) | (btnStart << 10) | (btnMode << 11);

  if (currentState != lastInputState) {
    updateOLED();
    lastInputState = currentState;
  }

  // Analog X/Y Axes Output
  int xAxis = 512;
  if (left)  xAxis = 0;
  if (right) xAxis = 1023;

  int yAxis = 512;
  if (up)   yAxis = 0;
  if (down) yAxis = 1023;

  Joystick.X(xAxis);
  Joystick.Y(yAxis);

  // Digital D-Pad (Hat Switch) Output
  int hatAngle = -1;
  if (up && right)        hatAngle = 45;
  else if (down && right) hatAngle = 135;
  else if (down && left)  hatAngle = 225;
  else if (up && left)    hatAngle = 315;
  else if (up)            hatAngle = 0;
  else if (right)         hatAngle = 90;
  else if (down)          hatAngle = 180;
  else if (left)          hatAngle = 270;

  Joystick.hat(hatAngle);

  // USB HID Buttons Mapping
  Joystick.button(1, btn1);
  Joystick.button(2, btn2);
  Joystick.button(3, btnA);
  Joystick.button(4, btnX);
  Joystick.button(5, btnY);
  Joystick.button(6, btnZ);
  Joystick.button(7, btnStart);
  Joystick.button(8, btnMode);

  Joystick.send_now();
  delay(1);
}
