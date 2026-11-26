#include <Arduino.h>
#include <Arduino_GFX_Library.h>

namespace {

constexpr uint8_t displayResetPin = 17;
constexpr uint8_t displayResetSignalInput = 36;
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

// int OutputPin[] = {L1_Strip, L2_Strip, L3_Strip, L1S_Strip, L2_Strip, L3S_Strip};
// int InputPin[] = {L1_ES, L2_ES, L3_ES, L1S_Strip, L2S_Strip, L3S_Strip};

constexpr size_t testCount = sizeof(wiringTests) / sizeof(wiringTests[0]);
constexpr uint16_t colorBlack = 0x0000;
constexpr uint16_t colorWhite = 0xFFFF;
constexpr uint16_t colorRow = 0x18E3;
constexpr uint16_t colorGreen = 0x07E0;
constexpr uint16_t colorRed = 0xF800;

Arduino_DataBus *displayBus =
    new Arduino_ESP32QSPI(6, 47, 18, 7, 48, 5);
Arduino_GFX *display = new Arduino_RM67162(displayBus, displayResetPin, 0);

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

bool runOneTest(const WiringTest &test) {

  if (test.source != displayResetPin) {
    digitalWrite(test.source, HIGH);
    pinMode(test.source, OUTPUT);
  }
  delay(5);

  bool expectedInputHigh = false;
  bool unexpectedInputHigh = false;
  for (uint8_t inputPin : inputPins) {
    const bool isHigh = readStableHigh(inputPin);
    if (inputPin == test.expectedInput) {
      expectedInputHigh = isHigh;
    } else if (inputPin != displayResetSignalInput && isHigh) {
      // GPIO36 is held high by the display-reset output while the display runs.
      unexpectedInputHigh = true;
    }
  }

  if (test.source != displayResetPin) {
    pinMode(test.source, INPUT);
  }
  return expectedInputHigh && !unexpectedInputHigh;

}

void drawResults() {
  if (!displayReady) {
    return;
  }

  const int16_t screenWidth = display->width();
  display->fillScreen(colorBlack);
  display->setTextColor(colorWhite);
  display->setTextSize(2);
  display->setCursor(12, 8);
  display->print("FUSEntinel Wire Test");
  display->drawFastHLine(12, 34, screenWidth - 24, 0x7BEF);

  uint8_t passed = 0;
  for (size_t index = 0; index < testCount; ++index) {
    const int16_t rowY = 42 + static_cast<int16_t>(index) * 31;
    const uint16_t statusColor = testResults[index] ? colorGreen : colorRed;
    passed += testResults[index];

    display->fillRoundRect(8, rowY, screenWidth - 16, 28, 4, colorRow);
    display->setTextColor(colorWhite);
    display->setTextSize(2);
    display->setCursor(18, rowY + 6);
    display->printf("GP%u -> GP%u", wiringTests[index].source,
                    wiringTests[index].expectedInput);

    const int16_t statusX = screenWidth - 102;
    display->fillRoundRect(statusX, rowY + 2, 88, 24, 4, statusColor);
    display->setTextColor(colorBlack);
    display->setCursor(statusX + 27, rowY + 6);
    display->print(testResults[index] ? "IO" : "NIO");
  }

  display->setTextColor(colorWhite);
  display->setTextSize(1);
  display->setCursor(12, 229);
  display->printf("%u/%u connections OK", passed, testCount);
}

// void wiringCheck() {

//   for (size_t index = 0; index < 6; ++index){



//   }

// }

void runWiringScan() {

  for (size_t index = 0; index < testCount; ++index) {
    testResults[index] = runOneTest(wiringTests[index]);
    Serial.printf("GP%u -> GP%u: %s\n", wiringTests[index].source,
                  wiringTests[index].expectedInput,
                  testResults[index] ? "IO" : "NIO");
  }
  drawResults();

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

  // GPIO17 also resets the AMOLED, so keep it deasserted while testing.
  digitalWrite(displayResetPin, HIGH);
  pinMode(displayResetPin, OUTPUT);

  runWiringScan();
}

void loop() {
  delay(1000);
  runWiringScan();
}
