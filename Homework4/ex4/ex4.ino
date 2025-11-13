
// 4-digit 7-segment display memory game
//
// this is a "simon says" style game where the player
// has to remember and repeat a 4-digit number sequence.
//
// features:
// - main menu with "play" and "score" options.
// - 4-digit 7-segment display (multiplexed).
// - joystick for menu navigation and number input.
// - buzzer for sound effects and jingles.
// - eeprom used to save the high score.
// - pause button to stop the game.
// - game speeds up as the score gets higher.

#include <SPI.h>
#include <EEPROM.h>

#define NOTE_C4  262
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_B4  494
#define NOTE_C5  523
#define NOTE_E5  659
#define NOTE_G5  784
#define NOTE_A5  880
#define NOTE_C6  1047

const int joystickButtonPin = 3;
const int joystickXPin = A0;
const int joystickYPin = A1;
const int buzzerPin = 9;
const int pauseButtonPin = 2;
const int latchPin = 10;
const int clockPin = 13;
const int dataPin = 11;
const int digitOne = 0;
const int digitTwo = 1;
const int digitThree = 2;
const int digitFour = 3;
const int displayPins[] = {4, 5, 6, 7};

const int displayCount = 4;
const int registerSize = 8;
const unsigned long displayRefreshDelayMs = 2;
unsigned long lastDisplayRefreshMs = 0;
byte displayBuffer[displayCount];
int activeDigitIndex = 0;
const int nextDigit = 1;
const unsigned long scrollDelayMs = 400;
unsigned long lastScrollMs = 0;
byte currentScrollStep = 0;
bool scoreScrollFlag = false;
byte currentSegment = 0;
const byte firstSegment = 0;
unsigned long lastSegmentTimeMs = 0;
const unsigned long defaultSweepSpeedMs = 50;

const int maxJoystickX = 1023;
const int minJoystickX = 0;
const int maxJoystickY = 1023;
const int minJoystickY = 0;
const int maxPossibleValue = 1023;

const int joystickXMinThreshold = 470;
const int joystickXMaxThreshold = 524;
const int joystickYMinThreshold = 470;
const int joystickYMaxThreshold = 524;
const int joystickAxisMiddle = 512;

int joystickXValue = 0;
int joystickYValue = 0;
int joystickButtonState = 0;

float joystickRightPercentage = 0;
float joystickLeftPercentage = 0;
float joystickUpPercentage = 0;
float joystickDownPercentage = 0;

// ---- Buzzer Settings ----
bool buzzerIsActive = false;
unsigned long buzzerStartTimeMs = 0;
unsigned int buzzerDurationMs = 0;
const unsigned int tickDurationMs = 50;
const unsigned int clickDurationMs = 100;
const unsigned int errorDurationMs = 200;

bool successJingleActive = false;
int jingleStep = 0;
unsigned long jingleStepStartTime = 0;

const int successMelody[] = { NOTE_C5, 0, NOTE_E5, 0, NOTE_G5, 0, NOTE_C6, 0 };
const int successTimings[] = { 100, 30, 100, 30, 100, 30, 100, 30 };
const int successStepCount = 8; // 4 notes + 4 pauses

const unsigned long baseSymbolOnMs = 400;
const unsigned long baseSymbolGapMs = 200;
unsigned long currentSymbolOnMs = 400;
unsigned long currentSymbolGapMs = 200;
const int symbolDifficultyTimeReduction = 20;
const int minSymbolTime = 40;
const int sequenceLength = 4;
int sequenceIndices[sequenceLength];
int currentSymbolIndex = 0;
bool showingSymbol = false;
unsigned long lastSymbolChangeMs = 0;
int userSequence[sequenceLength];
bool sequenceCorrect = false;
unsigned long resultStartMs = 0;
const unsigned long resultDisplayMs = 1500;
unsigned long inputStartMs = 0;
const unsigned long inputTimeoutMs = 100000;

const unsigned long successAnimationDurationMs = 1000;
const unsigned long successBlinkIntervalMs = 125;

const unsigned long menuAnimationTimeMs = 2000;
const unsigned long menuSweepTimeMs = 1000;

const int eepromAddressHighScore = 213;
const int minHighScore = 0;
const int maxHighScore = 9999;
int highScore = 0;
int currentScore = 0;

const int menuOptionPlay = 0;
const int menuOptionScore = 1;
const int menuOptionCount = 2;

const unsigned long scoreDisplayDurationMs = 2000;
unsigned long scoreDisplayStartMs = 0;

enum GameState { stateMenu, stateShowSequence, stateInput, statePause, stateResult, stateShowScore };
GameState currentState = stateMenu;

// the 8-bit patterns for each character
byte segmentEncodings[] = {
  B11111100, // 0
  B01100000, // 1
  B11011010, // 2
  B11110010, // 3
  B01100110, // 4
  B10110110, // 5
  B10111110, // 6
  B11100000, // 7
  B11111110, // 8
  B11110110, // 9
  B11101110, // A
  B00111110, // b
  B10011100, // C
  B01111010, // d
  B10011110, // E
  B10001110, // F
  B11001110, // P
  B00011100, // L
  B01110110, // y
  B00001010, // r
  B01111100, // U
  B00011110, // t
  B00000001, // .
  B00000000  // space
};
const int totalEncodings = sizeof(segmentEncodings);
const int firstEncoding = 0;
const int indexFrom0Difference = 1;

bool joystickButtonPressedFlag = false;
bool pauseButtonPressedFlag = false;
bool isUpActive = false;
bool isDownActive = false;
bool isLeftActive = false;
bool isRightActive = false;

// flags to make the joystick feel like one 'click' per push
bool upProcessed = false;
bool downProcessed = false;
bool leftProcessed = false;
bool rightProcessed = false;

int currentMenuOption = menuOptionPlay;
const int selectLastDigitOfNumber = 10;
const int takeOutTheLastDigitOfNumber = 10;
const int character0 = 0;
const int characterAfter9 = 10;
const int characterO = 0;  // Same as 0
const int character5 = 5;
const int characterS = 5;  // Same as 5
const int characterA = 10;
const int characterC = 12;
const int characterE = 14;
const int characterL = 17;
const int characterP = 16;
const int characterR = 19;
const int characterU = 20;
const int characterY = 18;
const int character9 = 9;
unsigned long lastBlinkMs = 0;
const int characterSpace = 23;
const int baseScore = 100;
const int scoreTimeDivizor = 1000;
unsigned long lastMenuSwitchMs = 0;
bool showingText = true;
const int firstStep = 0;
const int clearedSequenceGuess = 0;
const int baseTimeMs = 0;
const int blinkTimeChangeMs = 300;

const int step1 = 0;
const int step2 = 1;
const int step3 = 2;
const int step4 = 3;
const int step5 = 4;
const int step6 = 5;
const int numberOfSteps = 6;
const int nextStep = 1;

// -- predefined functions for ease of search

void playTone(unsigned int frequencyHz, unsigned int durationMs);
void updateBuzzer();
void writeRegister(byte encoding);
void setDisplayEncoding(byte digitIndex, int encodingIndex);
void refreshDisplay();
void animateSegmentSweep();
void clearDisplay();
void readJoystick();
void handlePauseState();
void loadHighScore();
bool saveHighScore(int newScore);
void showHighScore(int score);
void generateSequence();
void showSequence();
void checkSequence();
void showResult();
int calculateScoreWithTimeBonus(unsigned int timeLeft);
void handleMenuState();
void handleShowSequenceState();
void handleInputState();
void handleResultState();
void handleShowScoreState();
void buzzerTick();
void buzzerClick();
void buzzerSuccess();
void buzzerError();
void showPlay();
void showPause();
void showScore();
void showErr();

void playTone(unsigned int frequencyHz, unsigned int durationMs) {
  tone(buzzerPin, frequencyHz);
  buzzerIsActive = true;
  buzzerStartTimeMs = millis();
  buzzerDurationMs = durationMs;
}
void updateBuzzer() {
  unsigned long now = millis();

  if (successJingleActive) {
    // check if it's time to move to the next step
    if (now - jingleStepStartTime >= successTimings[jingleStep]) {
      jingleStep++;
      
      if (jingleStep >= successStepCount) {
        // jingle is over
        noTone(buzzerPin);
        successJingleActive = false;
      } else {
        // play the next step
        jingleStepStartTime = now;
        int note = successMelody[jingleStep];
        if (note > 0) {
          tone(buzzerPin, note); // play the note
        } else {
          noTone(buzzerPin); // this is a pause
        }
      }
    }
  }
  else if (buzzerIsActive && (now - buzzerStartTimeMs >= buzzerDurationMs)) {
    noTone(buzzerPin);
    buzzerIsActive = false;
  }
}
void writeRegister(byte encoding) {
  digitalWrite(latchPin, LOW);
  SPI.transfer(encoding);
  digitalWrite(latchPin, HIGH);
}
void setDisplayEncoding(byte digitIndex, int encodingIndex) {
  if (encodingIndex >= firstEncoding && encodingIndex < totalEncodings) {
    displayBuffer[digitIndex] = segmentEncodings[encodingIndex];
  } else {
    displayBuffer[digitIndex] = segmentEncodings[totalEncodings - indexFrom0Difference];
  }
}
void refreshDisplay() {
  if (millis() - lastDisplayRefreshMs < displayRefreshDelayMs) return;
  lastDisplayRefreshMs = millis();

  digitalWrite(displayPins[activeDigitIndex], HIGH);
  activeDigitIndex = (activeDigitIndex + nextDigit) % displayCount;
  writeRegister(displayBuffer[activeDigitIndex]);
  digitalWrite(displayPins[activeDigitIndex], LOW);
}
void clearDisplay() {
  for (byte i = 0; i < displayCount; i++)
    displayBuffer[i] = segmentEncodings[totalEncodings - indexFrom0Difference];
}
void animateSegmentSweep() {
  unsigned long now = millis();
  if (now - lastSegmentTimeMs < defaultSweepSpeedMs ) return;
  lastSegmentTimeMs = now;

  // the byte that is shifted by << position
  // lights up one segment at a time
  byte mask = B00000001 << (registerSize - indexFrom0Difference - currentSegment);
  for (byte d = 0; d < displayCount; d++) {
    displayBuffer[d] = mask;
  }
  currentSegment++;
  if (currentSegment >= registerSize) currentSegment = firstSegment;
}
void readJoystick() {
  joystickXValue = analogRead(joystickXPin);
  joystickYValue = analogRead(joystickYPin);
  joystickButtonState = !digitalRead(joystickButtonPin);

  if (joystickXValue > joystickXMaxThreshold) {
    if (!rightProcessed) {
      isRightActive = true;
      rightProcessed = true;
    }
    isLeftActive = false;
    leftProcessed = false;
  } else if (joystickXValue < joystickXMinThreshold) {
    if (!leftProcessed) {
      isLeftActive = true;
      leftProcessed = true;
    }
    isRightActive = false;
    rightProcessed = false;
  } else { // joystick is in the center, reset flags so one can push again
    isLeftActive = false;
    isRightActive = false;
    leftProcessed = false;
    rightProcessed = false;
  }

  if (joystickYValue > joystickYMaxThreshold) {
    if (!upProcessed) {
      isUpActive = true;
      upProcessed = true;
    }
    isDownActive = false;
    downProcessed = false;
  } else if (joystickYValue < joystickYMinThreshold) {
    if (!downProcessed) {
      isDownActive = true;
      downProcessed = true;
    }
    isUpActive = false;
    upProcessed = false;
  } else { // joystick is in the center, reset flags so one can push again
    isUpActive = false;
    isDownActive = false;
    upProcessed = false;
    downProcessed = false;
  }
}
void loadHighScore() {
  EEPROM.get(eepromAddressHighScore, highScore);
  if (highScore < minHighScore || highScore > maxHighScore) highScore = minHighScore;
  return;
}
bool saveHighScore(int newScore) {
  if (newScore > highScore) {
    highScore = newScore;
    EEPROM.put(eepromAddressHighScore, highScore);
    return true;
  }
  return false;
}
void showHighScore(int score) {
  int digits[displayCount];
  for (int i = displayCount - indexFrom0Difference; i >= 0; i--) {
    digits[i] = score % selectLastDigitOfNumber;
    score /= takeOutTheLastDigitOfNumber;
  }
  for (int i = 0; i < displayCount; i++) {
    setDisplayEncoding(i, digits[i]);
  }
}
void generateSequence() {
  for (int i = 0; i < sequenceLength; i++) {
    sequenceIndices[i] = random(character0, characterAfter9);
  }
  currentSymbolIndex = digitOne;
  showingSymbol = false;
  lastSymbolChangeMs = millis();
}
void showSequence() {
  unsigned long now = millis();

  if (now - lastSymbolChangeMs < (showingSymbol ? currentSymbolOnMs  : currentSymbolGapMs)) return;
  showingSymbol = !showingSymbol;
  lastSymbolChangeMs = now;

  if (showingSymbol) {
    for (int i = 0; i < displayCount; i++) {
      if (i == currentSymbolIndex) setDisplayEncoding(i, sequenceIndices[i]);
      else setDisplayEncoding(i, totalEncodings - indexFrom0Difference);
    }
    buzzerTick();
  } else {
    currentSymbolIndex++;
    if (currentSymbolIndex >= sequenceLength) {
      currentSymbolIndex = digitOne;
      showingSymbol = false;
      for (int i = 0; i < sequenceLength; i++) userSequence[i] = clearedSequenceGuess;
      inputStartMs = millis();
      joystickButtonPressedFlag = false;
      currentState = stateInput;
    }
  }
}
void checkSequence() {
  sequenceCorrect = true;
  for (int i = 0; i < sequenceLength; i++) {
    if (userSequence[i] != sequenceIndices[i]) {
      sequenceCorrect = false;
      break;
    }
  }

  if (sequenceCorrect) {
    unsigned long timeTaken = millis() - inputStartMs;
    currentScore += calculateScoreWithTimeBonus(inputTimeoutMs - timeTaken);

    bool isNewHighScore = saveHighScore(currentScore);
    if (isNewHighScore) {
      buzzerSuccess();
      animateSegmentSweep();
    }
    // make the game a little faster/harder for the next round
    currentSymbolOnMs = max(currentSymbolOnMs - symbolDifficultyTimeReduction, minSymbolTime);
    currentSymbolGapMs = max(currentSymbolGapMs - symbolDifficultyTimeReduction, minSymbolTime);
  } else {
    buzzerError();
    currentScore = minHighScore;
    currentSymbolOnMs = baseSymbolOnMs ;
    currentSymbolGapMs = baseSymbolGapMs;
  }

  resultStartMs = millis();
  currentState = stateResult;
}
void showResult() {
  unsigned long now = millis();
  unsigned long elapsed = now - resultStartMs;
  static unsigned long blinkMs = 0; // static variables to remember their values between loops
  static bool blinkState = false;

  if (sequenceCorrect) {
    if (elapsed < successAnimationDurationMs) {
      // play the win animation
      if (now - lastBlinkMs > successBlinkIntervalMs) {
        lastBlinkMs = now;
        blinkState = !blinkState;
      }

      if (blinkState) {
        setDisplayEncoding(digitOne, 0);
        setDisplayEncoding(digitTwo, characterSpace);
        setDisplayEncoding(digitThree, 0);
        setDisplayEncoding(digitFour, characterSpace);
      } else {
        setDisplayEncoding(digitOne, characterSpace);
        setDisplayEncoding(digitTwo, 0);
        setDisplayEncoding(digitThree, characterSpace);
        setDisplayEncoding(digitFour, 0);
      }

    }
    else if (elapsed < successAnimationDurationMs + resultDisplayMs) {
      showHighScore(currentScore);
    }
    else {
      // start next round
      generateSequence();
      currentState = stateShowSequence;
    }

  } else {
    showErr();

    if (elapsed >= resultDisplayMs) {
      joystickButtonPressedFlag = false;
      currentState = stateMenu;
    }
  }
}
int calculateScoreWithTimeBonus(unsigned int timeLeft) {
  return baseScore + timeLeft / scoreTimeDivizor;
}
void handleMenuState() {
  unsigned long now = millis();

  // switch between showing text and the idle animation
  if (showingText && (now - lastMenuSwitchMs > menuAnimationTimeMs)) {
    lastMenuSwitchMs = now;
    showingText = false;
  } else if (!showingText && (now - lastMenuSwitchMs > menuSweepTimeMs)) {
    lastMenuSwitchMs = now;
    showingText = true;
  }

  if (showingText) {
    if (currentMenuOption == menuOptionPlay) {
      scoreScrollFlag = false;
      showPlay();
    } else if (currentMenuOption == menuOptionScore) {
      scoreScrollFlag = true;
    }
  } else {
    scoreScrollFlag = false;
  }

  if (isUpActive || isLeftActive) {
    isUpActive = false;
    isLeftActive = false;
    currentMenuOption = (currentMenuOption - indexFrom0Difference + menuOptionCount) % menuOptionCount;
    buzzerTick();
    showingText = true;
    lastMenuSwitchMs = now;
    currentScrollStep = firstStep;
  }

  if (isDownActive || isRightActive) {
    isDownActive = false;
    isRightActive = false;
    currentMenuOption = (currentMenuOption + indexFrom0Difference) % menuOptionCount;
    buzzerTick();
    showingText = true;
    lastMenuSwitchMs = now;
    currentScrollStep = firstStep;
  }

  if (joystickButtonPressedFlag) {
    joystickButtonPressedFlag = false;
    buzzerClick();
    scoreScrollFlag = false;
    
    if (currentMenuOption == menuOptionPlay) {
      currentScore = minHighScore;
      generateSequence();
      currentState = stateShowSequence;
    } else if (currentMenuOption == menuOptionScore) {
      scoreDisplayStartMs = millis();
      currentState = stateShowScore;
    }
  }
}
void handleShowSequenceState() {
  showSequence();
}
void handleInputState() {
  unsigned long now = millis();
  
  static unsigned long lastBlinkMs = 0; // static variables to remember their values between loops
  static bool blinkState = false;

  if (isUpActive) {
    isUpActive = false;
    currentSymbolIndex = (currentSymbolIndex + nextDigit) % displayCount;
    buzzerTick();
  }

  if (isDownActive) {
    isDownActive = false;
    currentSymbolIndex = (currentSymbolIndex + displayCount - nextDigit) % displayCount;
    buzzerTick();
  }

  if (isLeftActive) {
    isLeftActive = false;
    userSequence[currentSymbolIndex]--;
    if (userSequence[currentSymbolIndex] < character0) userSequence[currentSymbolIndex] = character9;
    buzzerTick();
  }

  if (isRightActive) {
    isRightActive = false;
    userSequence[currentSymbolIndex]++;
    if (userSequence[currentSymbolIndex] >= characterAfter9) userSequence[currentSymbolIndex] = character0;
    buzzerTick();
  }
  
  if (now - lastBlinkMs > blinkTimeChangeMs) {
    lastBlinkMs = now;
    blinkState = !blinkState;
  }

  for (int d = 0; d < displayCount; d++) {
    if (d == currentSymbolIndex && blinkState) {
      setDisplayEncoding(d, totalEncodings - indexFrom0Difference);
    } else {
      setDisplayEncoding(d, userSequence[d]);
    }
  }

  if (joystickButtonPressedFlag) {
    joystickButtonPressedFlag = false;
    checkSequence();
  }

  if (now - inputStartMs > inputTimeoutMs) {
    currentScore = minHighScore;
    buzzerError();
    resultStartMs = millis();
    sequenceCorrect = false;
    currentState = stateResult;
  }
}
void handleShowScoreState() {
  showHighScore(highScore);

  unsigned long now = millis();
  if (now - scoreDisplayStartMs >= scoreDisplayDurationMs) {
    joystickButtonPressedFlag = false;
    currentState = stateMenu;
  }

  if (joystickButtonPressedFlag) {
    joystickButtonPressedFlag = false;
    buzzerClick();
    currentState = stateMenu;
  }
}
void handlePauseState() {
  static unsigned long blinkMs = 0; // static so they are declared once and then don't break
  static bool blinkState = false;

  if (millis() - blinkMs >= blinkTimeChangeMs) {
    blinkMs = millis();
    blinkState = !blinkState;
  }

  if (blinkState) showPause();
  else clearDisplay();

  if (joystickButtonPressedFlag) {
    joystickButtonPressedFlag = false;
    buzzerClick();
    currentState = stateMenu;
  }
}
void handleResultState() {
  showResult();
}
void buzzerTick() {
  playTone(NOTE_C6, tickDurationMs);
}
void buzzerClick() {
  playTone(NOTE_A5, clickDurationMs);
}
void buzzerSuccess() {
  noTone(buzzerPin); 
  buzzerIsActive = false; // cancel any simple tone
  successJingleActive = true; // start our jingle
  jingleStep = firstStep;
  jingleStepStartTime = millis();
  tone(buzzerPin, successMelody[0]); // play the first note
}
void buzzerError() {
  playTone(NOTE_A5, clickDurationMs);
}
void showPlay() {
  setDisplayEncoding(digitOne, characterP);
  setDisplayEncoding(digitTwo, characterL);
  setDisplayEncoding(digitThree, characterA);
  setDisplayEncoding(digitFour, characterY);
  return;
}
void showPause() {
  setDisplayEncoding(digitOne, characterP);
  setDisplayEncoding(digitTwo, characterA);
  setDisplayEncoding(digitThree, characterU);
  setDisplayEncoding(digitFour, characterS);
  return;
}
void showScore() {
  setDisplayEncoding(digitOne, characterS);
  setDisplayEncoding(digitTwo, characterC);
  setDisplayEncoding(digitThree, characterO);
  setDisplayEncoding(digitFour, characterR);
  return;
}
void showErr() {
  setDisplayEncoding(digitOne, characterE);
  setDisplayEncoding(digitTwo, characterR);
  setDisplayEncoding(digitThree, characterR);
  setDisplayEncoding(digitFour, characterSpace);
  return;
}
void showScoreScor() {
  setDisplayEncoding(digitOne, characterS);
  setDisplayEncoding(digitTwo, characterC);
  setDisplayEncoding(digitThree, characterO);
  setDisplayEncoding(digitFour, characterR);
  return;
}
void showScoreCore() {
  setDisplayEncoding(digitOne, characterC);
  setDisplayEncoding(digitTwo, characterO);
  setDisplayEncoding(digitThree, characterR);
  setDisplayEncoding(digitFour, characterE);
  return;
}
void showScoreOre_() {
  setDisplayEncoding(digitOne, characterO);
  setDisplayEncoding(digitTwo, characterR);
  setDisplayEncoding(digitThree, characterE);
  setDisplayEncoding(digitFour, characterSpace);
  return;
}
void showScoreRe_s() {
  setDisplayEncoding(digitOne, characterR);
  setDisplayEncoding(digitTwo, characterE);
  setDisplayEncoding(digitThree, characterSpace);
  setDisplayEncoding(digitFour, characterS);
  return;
}
void showScoreE_sc() {
  setDisplayEncoding(digitOne, characterE);
  setDisplayEncoding(digitTwo, characterSpace);
  setDisplayEncoding(digitThree, characterS);
  setDisplayEncoding(digitFour, characterC);
  return;
}
void showScore_sco() {
  setDisplayEncoding(digitOne, characterSpace);
  setDisplayEncoding(digitTwo, characterS);
  setDisplayEncoding(digitThree, characterC);
  setDisplayEncoding(digitFour, characterO);
  return;
}
void updateScrollScore() {
  unsigned long now = millis();
  if (now - lastScrollMs < scrollDelayMs) return;
  lastScrollMs = now;

  switch (currentScrollStep) {
    case step1: showScoreScor(); break;
    case step2: showScoreCore(); break;
    case step3: showScoreOre_(); break;
    case step4: showScoreRe_s(); break;
    case step5: showScoreE_sc(); break;
    case step6: showScore_sco(); break;
  }

  currentScrollStep = (currentScrollStep + nextStep) % numberOfSteps ;
}
void pauseButtonPressed() {
  pauseButtonPressedFlag = true;
}
void joystickButtonPressed() {
  joystickButtonPressedFlag = true;
}

// ==========================================================

void setup() {
  SPI.begin();
  SPI.setBitOrder(MSBFIRST);

  pinMode(joystickButtonPin, INPUT_PULLUP);
  pinMode(joystickXPin, INPUT);
  pinMode(joystickYPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(latchPin, OUTPUT);
  pinMode(clockPin, OUTPUT);
  pinMode(dataPin, OUTPUT);
  pinMode(pauseButtonPin, INPUT_PULLUP);

  for (int i = 0; i < displayCount; i++) {
    pinMode(displayPins[i], OUTPUT);
    digitalWrite(displayPins[i], HIGH);
  }

  attachInterrupt(digitalPinToInterrupt(pauseButtonPin), pauseButtonPressed, FALLING);
  attachInterrupt(digitalPinToInterrupt(joystickButtonPin), joystickButtonPressed, FALLING);

  randomSeed(analogRead(A3));
  loadHighScore();
  currentState = stateMenu;

  // EEPROM.put(eepromAddressHighScore, 0);
}

void loop() {
  readJoystick();
  updateBuzzer();
  refreshDisplay();

  if (scoreScrollFlag) {
    updateScrollScore();
  }

  if (pauseButtonPressedFlag) {
    pauseButtonPressedFlag = false;

    if (currentState != stateMenu && currentState != statePause) {
      buzzerClick();
      currentState = statePause;
    } else if (currentState == statePause) {
      buzzerClick();
      currentState = stateMenu;
    }
  }

  switch (currentState) {
    case stateMenu: handleMenuState(); break;
    case stateShowSequence: handleShowSequenceState(); break;
    case stateInput: handleInputState(); break;
    case statePause: handlePauseState(); break;
    case stateResult: handleResultState(); break;
    case stateShowScore: handleShowScoreState(); break;
  }
}

// -- debug --

void joystickPrintValues() {

  Serial.println();
  Serial.print("X: ");
  Serial.print(joystickXValue);
  Serial.print(" | Y: ");
  Serial.println(joystickYValue);

  Serial.print("Right: ");
  Serial.print(joystickRightPercentage);
  Serial.print("% | Left: ");
  Serial.print(joystickLeftPercentage);
  Serial.print("% | Up: ");
  Serial.print(joystickUpPercentage);
  Serial.print("% | Down: ");
  Serial.print(joystickDownPercentage);
  Serial.print("% | Button: ");
  Serial.println(joystickButtonState);
}