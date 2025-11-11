const int joystickButtonPin = 3;
const int joystickXPin = A0;
const int joystickYPin = A1;
const int buzzerPin = 9;
const int latchPin = 11;
const int clockPin = 10;
const int dataPin = 12;
const int displayPins[] = {4, 5, 6, 7};

const int displayCount = 4;
const int registerSize = 8;
const unsigned long displayRefreshDelayMs = 2; // short delay prevents flicker
unsigned long lastDisplayRefreshMs = 0;
int displayBuffer[displayCount][registerSize];
int activeDigitIndex = 0;

const int joystickCenter = 512;
const int joystickDeadband = 42;
const int joystickXMinThreshold = joystickCenter - joystickDeadband;
const int joystickXMaxThreshold = joystickCenter + joystickDeadband;
const int joystickYMinThreshold = joystickCenter - joystickDeadband;
const int joystickYMaxThreshold = joystickCenter + joystickDeadband;

int joystickXValue = 0;
int joystickYValue = 0;
int joystickButtonState = 0;

bool buzzerIsActive = false;
unsigned long buzzerStartTimeMs = 0;
unsigned int buzzerDurationMs = 0;
const unsigned int tickFrequencyHz = 1000;
const unsigned int clickFrequencyHz = 800;
const unsigned int tickDurationMs = 50;
const unsigned int clickDurationMs = 100;

int segmentEncodings[][registerSize] = {
  {1,1,1,1,1,1,0,0}, // 0
  {0,1,1,0,0,0,0,0}, // 1
  {1,1,0,1,1,0,1,0}, // 2
  {1,1,1,1,0,0,1,0}, // 3
  {0,1,1,0,0,1,1,0}, // 4
  {1,0,1,1,0,1,1,0}, // 5
  {1,0,1,1,1,1,1,0}, // 6
  {1,1,1,0,0,0,0,0}, // 7
  {1,1,1,1,1,1,1,0}, // 8
  {1,1,1,1,0,1,1,0}, // 9
  {1,1,1,0,1,1,1,0}, // A
  {0,0,1,1,1,1,1,0}, // b
  {1,0,0,1,1,1,0,0}, // C
  {0,1,1,1,1,0,1,0}, // d
  {1,0,0,1,1,1,1,0}, // E
  {1,0,0,0,1,1,1,0}, // F
  {1,1,0,0,1,1,1,0}, // P
  {0,0,0,1,1,1,0,0}, // L
  {0,1,1,1,0,1,1,0}, // y (4-based Y)
  {0,0,0,0,0,0,0,1}  // .
};
const int totalEncodings = sizeof(segmentEncodings) / registerSize;

enum GameState { stateMenu, stateShowSequence, stateInput };
GameState currentState = stateMenu;

const unsigned long symbolOnMs = 400;
const unsigned long symbolGapMs = 200;
const int sequenceLength = 4;
int sequenceIndices[sequenceLength];
int currentSymbolIndex = 0;
bool showingSymbol = false;
unsigned long lastSymbolChangeMs = 0;

void setup() {
  pinMode(joystickButtonPin, INPUT_PULLUP);
  pinMode(joystickXPin, INPUT);
  pinMode(joystickYPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(latchPin, OUTPUT);
  pinMode(clockPin, OUTPUT);
  pinMode(dataPin, OUTPUT);
  for (int i = 0; i < displayCount; i++) {
    pinMode(displayPins[i], OUTPUT);
    digitalWrite(displayPins[i], LOW);
  }
  randomSeed(analogRead(A3)); // floating analog pin adds randomness
}

void playTone(unsigned int frequencyHz, unsigned int durationMs) {
  tone(buzzerPin, frequencyHz);
  buzzerIsActive = true;
  buzzerStartTimeMs = millis();
  buzzerDurationMs = durationMs;
}

void updateBuzzer() {
  if (buzzerIsActive && millis() - buzzerStartTimeMs >= buzzerDurationMs) {
    noTone(buzzerPin);
    buzzerIsActive = false;
  }
}

void writeRegister(int bits[]) {
  digitalWrite(latchPin, LOW);
  for (int i = 0; i < registerSize; i++) {
    digitalWrite(clockPin, LOW);
    digitalWrite(dataPin, bits[i]);
    digitalWrite(clockPin, HIGH);
  }
  digitalWrite(latchPin, HIGH);
}

void setDisplayEncoding(int digitIndex, int encodingIndex) {
  for (int i = 0; i < registerSize; i++)
    displayBuffer[digitIndex][i] = segmentEncodings[encodingIndex][i];
}

void refreshDisplay() {
  if (millis() - lastDisplayRefreshMs < displayRefreshDelayMs) return;
  lastDisplayRefreshMs = millis();
  digitalWrite(displayPins[activeDigitIndex], LOW);
  writeRegister(displayBuffer[activeDigitIndex]);
  digitalWrite(displayPins[activeDigitIndex], HIGH);
  activeDigitIndex = (activeDigitIndex + 1) % displayCount;
}

void readJoystick() {
  joystickXValue = analogRead(joystickXPin);
  joystickYValue = analogRead(joystickYPin);
  joystickButtonState = !digitalRead(joystickButtonPin);
}

bool isUp() { return joystickYValue >= joystickYMaxThreshold; }
bool isDown() { return joystickYValue <= joystickYMinThreshold; }
bool isLeft() { return joystickXValue <= joystickXMinThreshold; }
bool isRight() { return joystickXValue >= joystickXMaxThreshold; }

void generateSequence() {
  for (int i = 0; i < sequenceLength; i++)
    sequenceIndices[i] = random(0, 10); // digits only for simplicity
}

void showPlayMessage() {
  setDisplayEncoding(0, 16); // P
  setDisplayEncoding(1, 17); // L
  setDisplayEncoding(2, 10); // A
  setDisplayEncoding(3, 18); // y
}

void handleMenu() {
  showPlayMessage(); // menu shows "play"
  if (joystickButtonState == 1) { // press to start
    playTone(clickFrequencyHz, clickDurationMs);
    generateSequence();
    currentSymbolIndex = 0;
    showingSymbol = false;
    lastSymbolChangeMs = millis();
    currentState = stateShowSequence;
  }
}

void handleShowSequence() {
  unsigned long now = millis();
  if (now - lastSymbolChangeMs >= (showingSymbol ? symbolOnMs : symbolGapMs)) {
    showingSymbol = !showingSymbol;
    lastSymbolChangeMs = now;
    if (showingSymbol) {
      for (int d = 0; d < displayCount; d++) {
        if (d == currentSymbolIndex)
          setDisplayEncoding(d, sequenceIndices[d]);
        else
          setDisplayEncoding(d, 19); // dot as blank
      }
      playTone(tickFrequencyHz, tickDurationMs);
    } else {
      currentSymbolIndex++;
      if (currentSymbolIndex >= sequenceLength) {
        currentSymbolIndex = 0;
        currentState = stateInput;
      }
    }
  }
}

void handleInput() {
  // placeholder for player input logic
  if (joystickButtonState == 1) {
    playTone(clickFrequencyHz, clickDurationMs);
    currentState = stateMenu;
  }
}

void loop() {
  readJoystick();
  updateBuzzer();
  refreshDisplay();

  switch (currentState) {
    case stateMenu: handleMenu(); break;
    case stateShowSequence: handleShowSequence(); break;
    case stateInput: handleInput(); break;
  }
}
