#include <Arduino.h>
#include <Arduino_GFX_Library.h>

constexpr uint8_t inputPins[] = {21, 26, 33, 34, 35, 36};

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

struct WiringTest {
  uint8_t source;
  uint8_t expectedInput;
};

constexpr WiringTest wiringTests[] = {
    {L1_Strip, L1_ES},
    {L2_Strip, L2_ES},
    {L3_Strip, L3_ES},
    {L1S_Strip, L1S_ES},
    {L2S_Strip, L2S_ES},
    {L3S_Strip, L3S_ES},
};

int OutputPin[] = {L1_Strip, L2_Strip, L3_Strip, L1S_Strip, L2S_Strip, L3S_Strip};
int InputPin[] = {L1_ES, L2_ES, L3_ES, L1S_ES, L2S_ES, L3S_ES};
int State_Pin[] = {0,0,0,0,0,0};
const char* Name[] = {"L1", "L2", "L3", "L1S", "L2S", "L3S"};

constexpr size_t testCount = sizeof(wiringTests) / sizeof(wiringTests[0]);
constexpr uint16_t colorBlack = 0x0000;
constexpr uint16_t colorWhite = 0xFFFF;
constexpr uint16_t colorRow = 0x18E3;
constexpr uint16_t colorGreen = 0x07E0;
constexpr uint16_t colorRed = 0xF800;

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

bool readStableHigh(uint8_t pin) {
  uint8_t highSamples = 0;
  for (uint8_t sample = 0; sample < 5; ++sample) {
    highSamples += digitalRead(pin) == HIGH;
    delay(2);
  }
  return highSamples >= 4;
}


void drawResults() {
  if (!displayReady) {
    return;
  }

  display->fillScreen(colorBlack);
  display->setTextColor(colorWhite);
  display->setTextSize(4);

  const int16_t screenWidth = display->width(); //536
  const int16_t screenHeight = display->height(); //240

  for (uint8_t check = 0; check < 6; ++check){

    if (InputPin[check] == State_Pin[check]){

      display->fillRoundRect(0+(89*check), 0, 86, 240, 4, colorGreen);

      display->setCursor(12+(89*check), 120);
      display->print(Name[check]);

    } else {

      display->setCursor(12, check*30);
      display->print(0);

    }

  }
}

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

  displayReady = display->begin();
  if (displayReady) {
    display->setRotation(1);
  } else {
    Serial.println("AMOLED initialization failed; scan continues over serial");
  }

  for (uint8_t inputPin : inputPins) {
    pinMode(inputPin, INPUT_PULLDOWN);
  }

  wiringCheck();
  drawResults();
}

void loop() {
  delay(1000);
  wiringCheck();
  drawResults();
}
