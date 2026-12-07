#include <Arduino.h>
#include <Arduino_GFX_Library.h>

// Pins used to sense continuity on the six external test inputs.
constexpr uint8_t inputPins[] = {21, 26, 33, 34, 35, 36};

// GPIO assignments for the source strips and corresponding continuity sense pins.
#define L1_Strip 17
#define L2_Strip 16
#define L3_Strip 10
#define L1S_Strip 4
#define L2S_Strip 38
#define L3S_Strip 37

#define L1_ES 36
#define L2_ES 35
#define L3_ES 34
#define L1S_ES 21
#define L2S_ES 26
#define L3S_ES 33

// Maps each driven strip pin to the input pin that should detect it.
struct WiringTest {
  uint8_t source;
  uint8_t expectedInput;
};

constexpr WiringTest wiringTests[] = {
    {L1_Strip, L1_ES},
    {L1S_Strip, L1S_ES},
    {L2_Strip, L2_ES},
    {L2S_Strip, L2S_ES},
    {L3_Strip, L3_ES},    
    {L3S_Strip, L3S_ES},
};

// Ordered arrays keep source, sense, status, and display-name data aligned.
int OutputPin[] = {L1_Strip, L2_Strip, L3_Strip, L1S_Strip, L2S_Strip, L3S_Strip};
int InputPin[] = {L1_ES, L2_ES, L3_ES, L1S_ES, L2S_ES, L3S_ES};
int State_Pin[] = {0,0,0,0,0,0};
const char* Name[] = {"L1", "L1S", "L2", "L2S", "L3", "L3S"};

// Main switch sense/output pins and the rotary selector sense pin.
int SwitchInput = 13;
int SwitchOutput = 14;

int SwitchSwitch = 2;

constexpr size_t testCount = sizeof(wiringTests) / sizeof(wiringTests[0]);
constexpr uint16_t colorBlack = 0x0000;
constexpr uint16_t colorWhite = 0xFFFF;
constexpr uint16_t colorGreen = 0x07E0;
constexpr uint16_t colorRed = 0xF800;
constexpr uint16_t colorGrey = 0x8410;

// QSPI bus configuration for the Waveshare AMOLED panel.
Arduino_DataBus *displayBus =
    new Arduino_ESP32QSPI(6, 47, 18, 7, 48, 5);

class WaveshareRM67162 : public Arduino_RM67162 {
public:
  using Arduino_RM67162::Arduino_RM67162;

protected:
  void tftInit() override {
    _bus->beginWrite();
    _bus->writeCommand(0x11);
    _bus->endWrite();
    delay(120);

    _bus->beginWrite();
    _bus->writeC8D8(0x3A, 0x55);
    _bus->writeC8D8(0x51, 0x00);
    _bus->endWrite();

    _bus->beginWrite();
    _bus->writeCommand(0x29);
    _bus->endWrite();
    delay(120);

    _bus->beginWrite();
    _bus->writeC8D8(0x51, 0xD0);
    _bus->endWrite();
  }
};

Arduino_GFX *display = new WaveshareRM67162(displayBus, GFX_NOT_DEFINED, 0);

bool displayReady = false;
bool testResults[testCount] = {};
int displayedStatus[testCount] = {-1, -1, -1, -1, -1, -1};

// Debounce a digital input by requiring most samples to read HIGH.
bool readStableHigh(uint8_t pin) {
  uint8_t highSamples = 0;
  for (uint8_t sample = 0; sample < 5; ++sample) {
    highSamples += digitalRead(pin) == HIGH;
    delay(2);
  }
  return highSamples >= 4;
}


// Render wiring and selector status when the AMOLED is available.
void drawResults() {
  if (!displayReady) {
    return;
  }

  for (uint8_t check = 0; check < 6; ++check){
    const int status = InputPin[check] == State_Pin[check] ? 1 : 0;
    if (displayedStatus[check] == status) {
      continue;
    }

    // Resolution 536x240

    const int16_t columnY = 89 * check;
    const bool connected = status == 1;
    display->fillRoundRect(60, columnY, 180, 84, 6, connected ? colorGreen : colorRed);
    display->setTextColor(colorBlack);
    display->setTextSize(4);
    display->setCursor(80, columnY + 30);
    display->print(Name[check]);
    display->setCursor(160, columnY + 30);
    display->print(connected ? "IO" : "NIO");

    displayedStatus[check] = status;
  }

  bool SwitchSwitchState = readStableHigh(SwitchSwitch);
  bool SwitchState = readStableHigh(SwitchInput);

  if (SwitchSwitchState == LOW){

    if (SwitchState == LOW){

      display->fillRoundRect(0, 0, 56, 529, 6, colorRed);

    } else {

      display->fillRoundRect(0, 0, 56, 529, 6, colorGreen);

    }
    
  } else{

    display->fillRoundRect(0, 0, 56, 529, 6, colorGrey);

  }

  int startpoint = 165;
  int offset = 32;

  display->setCursor(20, startpoint);
  display->print("S");
  display->setCursor(20, startpoint+offset);
  display->print("W");
  display->setCursor(20, startpoint+(offset*2));
  display->print("I");
  display->setCursor(20, startpoint+(offset*3));
  display->print("T");
  display->setCursor(20, startpoint+(offset*4));
  display->print("C");
  display->setCursor(20, startpoint+(offset*5));
  display->print("H");

}

// Drive each strip briefly and record the first sense pin that responds.
void wiringCheck() {

  for (uint8_t out = 0; out < 6; ++out){
    int result = -1;

    digitalWrite(OutputPin[out], HIGH);
    pinMode(OutputPin[out], OUTPUT);
    delay(5);   

    for (uint8_t in = 0; in < 6; ++in){

      bool inState = readStableHigh(InputPin[in]);

      if (inState == HIGH) {

        result = InputPin[in];
        break;

      }

    }

    State_Pin[out] = result;

    digitalWrite(OutputPin[out], LOW);

  }

}

void setup() {
  Serial.begin(115200);
  delay(300);

  // Initialize the AMOLED and fall back to serial-only operation if it fails.
  displayReady = display->begin();
  if (displayReady) {
    display->setRotation(4);
    display->fillScreen(colorBlack);
  } else {
    Serial.println("AMOLED initialization failed; scan continues over serial");
  }

  // Configure continuity inputs with pull-down resistors.
  for (uint8_t inputPin : inputPins) {
    pinMode(inputPin, INPUT_PULLDOWN);
  }

  // Enable the switch-output rail and configure selector switch sensing.
  digitalWrite(SwitchOutput, HIGH);
  pinMode(SwitchOutput, OUTPUT);

  pinMode(SwitchSwitch, INPUT);

  // wiringCheck();
  // drawResults();
}

void loop() {
  // Recheck the wiring and refresh the status display periodically.
  delay(250);
  wiringCheck();
  drawResults();
}
