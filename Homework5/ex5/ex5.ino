// endless runner game for 16x2 lcd
//
// features:
// - main menu with "Start", "Scores", and "About" options.
// - side scrolling platformer mechanics.
// - variable jump height with landing lag.
// - buzzer for sound effects.
// - eeprom used to save top 3 high scores.
// - custom graphics: player, fire, and cups.

#include <LiquidCrystal.h>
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

// -- hardware pins --
const int rsPin = 9;
const int enPin = 8;
const int d4Pin = 7;
const int d5Pin = 6;
const int d6Pin = 5;
const int d7Pin = 4;
const int joyYPin = A1;
const int joyBtnPin = 3;
const int buzzerPin = 11;
const int randomPin = A5; 

// game constants
const int baudRate = 9600;
const int lcdCols = 16;
const int lcdRows = 2;
const int scoreCol = 13;
const int playerColumn = 1;

const int gameSpeedStart = 350;
const int gameSpeedMax = 200;
const int speedStep = 20;
const int scoreLevel = 50; 

const int jumpDistance = 5; 
const int cooldownTime = 4; 

const int debounceTime = 200;
const int stateDelay = 500;
const int scorePageTime = 2000;
const int aboutPageTime = 2000;
const int resetHoldTime = 2000;
const int formatHoldTime = 1000;
const int msgResetDuration = 1000;
const int menuScrollDelay = 250;

const int probCoinAir = 10;
const int probCoinGround = 20;
const int probSpike = 40;
const int probStalactite = 60;
const int probHazardCup = 30;
const int randomResolution = 100;

const int joyThresholdLow = 200;
const int joyThresholdHigh = 800;

// Menu Options
const int menuOptionStart = 0;
const int menuOptionScores = 1;
const int menuOptionAbout = 2;
const int menuMaxIndex = 2;

// Page Counts & Indices
const int totalScorePages = 2;
const int totalAboutPages = 2;
const int aboutPageIndexRobotics = 0;

//  audio settings
const int toneMenuMoveDur = 20;
const int toneMenuSelectDur = 100;
const int toneJumpDur = 50;
const int toneResetDur = 300;
const int toneGameOverDur = 500;
const int toneCoinDur = 50;

// memory settings
const int eepromStartAddress = 10;
const int eepromResetCode = 148; 
const int eepromResetCodeAddress = 0;
const int highScoreCount = 3;
const int nameLen = 4;
const int entrySize = 6; 
const int asciiMin = 32;
const int asciiMax = 126;

// Custom characters 
const byte charPlayer = 0;
const byte charFire = 1;
const byte charCup = 2;
const byte charStalactite = 3;
const byte charEmpty = 32;

// bitmaps
byte bmpPlayer[8] = {
  B01110,
  B01110,
  B00100,
  B01110,
  B10101,
  B00100,
  B01010,
  B10001
};

byte bmpFire[8] = {
  B00100,
  B00100,
  B01010,
  B01010,
  B10101,
  B10101,
  B11111,
  B01110
};

byte bmpCup[8] = {
  B00000,
  B11111,
  B10001,
  B11111,
  B00100,
  B00100,
  B01110,
  B00000
};

byte bmpStalactite[8] = {
  B11111,
  B11111,
  B11111,
  B01110,
  B00100,
  B00000,
  B00000,
  B00000
};

// -- global variables --
const int stateMenu = 0;
const int statePlaying = 1;
const int stateGameOver = 2;
const int stateScores = 3;
const int stateFormatting = 4;
const int stateAbout = 5; 
const int stateResetMsg = 6; 
int gameState = stateMenu;
const unsigned int initialScore = 0;
const byte playerStartRow = 1;
const bool initialJumpState = false;
const byte initialHazardCooldown = 0;
const byte initialLandingLag = 0;

char gameMap[lcdRows][lcdCols];
int playerRow = 1;
int gameScore = 0;
unsigned long lastMoveTime = 0;
int currentSpeed = 0;

bool isJumping = false;
byte jumpSteps = 0;   
byte landingLag= 0;  
const byte floorRow = 1;
const byte landingPenalty = 1;
const byte jumpReset = 0;

bool gameChanged = true; 
byte hazardCooldown = 0;

int menuSelection = 0;
unsigned long lastMenuMove = 0;

bool lastBtnState = HIGH;
unsigned long lastDebounce = 0;
unsigned long toneEnd = 0;
unsigned long stateStart = 0;
unsigned long btnPressStart = 0;

bool waitForRelease = false; 
const unsigned int cupScoreBonus = 10;

LiquidCrystal lcd(rsPin, enPin, d4Pin, d5Pin, d6Pin, d7Pin);

// Function predeclarations 
void playTone(int freq, int dur);
void saveScore(int newScore);
void resetHighScores();
void printScore(int addr, int rank);
void showScores(unsigned long now);
void showAbout(unsigned long now); 
void drawGameOver();
void drawGame();
void drawMenu();
void generateCol(int col);
void checkCollision();
void updateGame(unsigned long now, bool holdJump);
void startGame(unsigned long now);
void changeState(int newState, unsigned long now);

void setup() {
  Serial.begin(baudRate);
  pinMode(joyBtnPin, INPUT_PULLUP);
  pinMode(buzzerPin, OUTPUT);
  
  lcd.begin(lcdCols, lcdRows);
  lcd.createChar(charPlayer, bmpPlayer);
  lcd.createChar(charFire, bmpFire);
  lcd.createChar(charCup, bmpCup);
  lcd.createChar(charStalactite, bmpStalactite);
  
  randomSeed(analogRead(randomPin));

  for(int r = 0; r < lcdRows; r++) {
    for(int c = 0; c < lcdCols; c++) gameMap[r][c] = charEmpty;
  }

  if (EEPROM.read(eepromResetCodeAddress) != eepromResetCode) {
    lcd.clear();
    lcd.print("Formatting...");
    EEPROM.put(eepromResetCodeAddress, eepromResetCode);
    
    for(int i = 0; i < highScoreCount; i++) {
      int addr = eepromStartAddress + (i * entrySize);
      char name[nameLen] = "CPU";
      int score = 0;
      EEPROM.put(addr, name);
      EEPROM.put(addr + nameLen, score);
    }
    
    gameState = stateFormatting;
    stateStart = millis();
  } else {
    gameState = stateMenu;
  }}

void loop() {
  unsigned long now = millis();
  
  int joyY = analogRead(joyYPin);
  int btnVal = digitalRead(joyBtnPin);
  bool btnPressed = false;
  bool holdJump = (joyY < joyThresholdLow) || (btnVal == LOW);
  
  if (btnVal == LOW && lastBtnState == HIGH && (now - lastDebounce > debounceTime)) {
    btnPressed = true;
    lastDebounce = now;
  }
  lastBtnState = btnVal;

  if (now > toneEnd) noTone(buzzerPin);

  switch (gameState) {
    case stateMenu:
      drawMenu();
      
      if (now - lastMenuMove > menuScrollDelay) { 
        if (joyY < joyThresholdLow) { // UP
           menuSelection--;
           if (menuSelection < 0) menuSelection = menuMaxIndex; 
           gameChanged = true;
           playTone(NOTE_A5, toneMenuMoveDur);
           lastMenuMove = now;
        }
        else if (joyY > joyThresholdHigh) { // DOWN
           menuSelection++;
           if (menuSelection > menuMaxIndex) menuSelection = 0; 
           gameChanged = true;
           playTone(NOTE_A5, toneMenuMoveDur);
           lastMenuMove = now;
        }
      }

      if (btnPressed) {
        playTone(NOTE_C6, toneMenuSelectDur);
        if (menuSelection == menuOptionStart) startGame(now);
        else if (menuSelection == menuOptionScores) changeState(stateScores, now);
        else if (menuSelection == menuOptionAbout) changeState(stateAbout, now);
      }
      break;

    case statePlaying:
      updateGame(now, holdJump);
      
      if (gameState == statePlaying && gameChanged) {
          drawGame();
          gameChanged = false;
      }
      
      if ((btnPressed || (joyY < joyThresholdLow && !isJumping)) && playerRow == 1 && landingLag == 0) {
          playerRow = 0;
          isJumping = true;
          jumpSteps = jumpDistance;
          playTone(NOTE_E5, toneJumpDur);
          gameChanged = true;
      }
      break;

    case stateGameOver:
      if (gameChanged) {
        drawGameOver();
        gameChanged = false;
      }
      if (btnPressed && (now - stateStart > stateDelay)) {
        changeState(stateMenu, now);
      }
      break;

    case stateScores:
      showScores(now);
      
      if (waitForRelease) {
        if (btnVal == HIGH) waitForRelease = false;
        break; 
      }
      
      if (btnVal == LOW) {
        if (btnPressStart == 0) btnPressStart = now;
        if (now - btnPressStart > resetHoldTime) {
          playTone(NOTE_B4, toneResetDur);
          resetHighScores();
          changeState(stateResetMsg, now); 
        }
      } else {
        if (btnPressStart != 0) {
           if (now - btnPressStart < resetHoldTime) {
             changeState(stateMenu, now);
           }
           btnPressStart = 0;
        }
      }
      break;

    case stateResetMsg:
      if (gameChanged) {
         lcd.setCursor(0, 0);
         lcd.print("Scores Reset!");
         gameChanged = false;
      }
      if (now - stateStart > msgResetDuration) {
         changeState(stateScores, now);
      }
      break;

    case stateAbout: 
      showAbout(now);
      
      if (waitForRelease) {
        if (btnVal == HIGH) waitForRelease = false;
        break; 
      }

      if (btnPressed) {
         changeState(stateMenu, now);
      }
      break;

    // it's purpose is for the initial formating, when the resetCode is not the same
    case stateFormatting:
      if (now - stateStart > formatHoldTime) {
        changeState(stateMenu, now);
      }
      break;
  }}

void changeState(int newState, unsigned long now) {
  gameState = newState;
  stateStart = now;
  lcd.clear();
  gameChanged = true;
  btnPressStart = 0;
  
  if (newState == stateScores || newState == stateMenu || newState == stateAbout) {
    waitForRelease = true;
  } else {
    waitForRelease = false;
  }}

void startGame(unsigned long now) {
  changeState(statePlaying, now);
  gameScore = initialScore;
  playerRow = playerStartRow;
  currentSpeed = gameSpeedStart;
  isJumping = false;
  hazardCooldown = initialHazardCooldown;
  landingLag = initialLandingLag;
  
  // Clears the display buffer
  for(int r = 0; r < lcdRows; r++) 
    for(int c = 0; c < lcdCols; c++) 
      gameMap[r][c] = charEmpty;}

void updateGame(unsigned long now, bool holdJump) {
  if (now - lastMoveTime > currentSpeed) {
    lastMoveTime = now;
    gameScore++;
    gameChanged = true;
    
    if (landingLag > 0) landingLag--;
    
    if (isJumping) {
        // cut jump short on release
        if (!holdJump) jumpSteps = jumpReset;
        else if (jumpSteps > 0) jumpSteps--;

        // max jump length check
        if (jumpSteps == jumpReset) {
            playerRow = floorRow; 
            isJumping = false;
            landingLag = landingPenalty; 
        }
    } 
    
    if (gameScore % scoreLevel == 0 && currentSpeed > gameSpeedMax) {
      currentSpeed -= speedStep;
    }
    
    for(int r = 0; r < lcdRows; r++) {
      for(int c = 0; c < lcdCols - 1; c++) {
        gameMap[r][c] = gameMap[r][c+1];
      }
    }
    
    generateCol(lcdCols - 1);
    checkCollision();
  }}

void checkCollision() {
    char obj = gameMap[playerRow][playerColumn];
    
    if (obj == charFire || obj == charStalactite) {
      playTone(NOTE_C4, toneGameOverDur);
      saveScore(gameScore);
      changeState(stateGameOver, millis());
    } else if (obj == charCup) {
      gameScore += cupScoreBonus;
      gameMap[playerRow][playerColumn] = charEmpty;
      playTone(NOTE_G5, toneCoinDur);
    }}

void generateCol(int col) {
    gameMap[0][col] = charEmpty;
    gameMap[1][col] = charEmpty;

    if (hazardCooldown > 0) {
        hazardCooldown--;
        if (random(0, randomResolution) < probHazardCup) gameMap[1][col] = charCup;
        return;
    }

    int r = random(0, randomResolution);
    if (r < probCoinAir) gameMap[0][col] = charCup;
    else if (r < probCoinGround) gameMap[1][col] = charCup;
    else if (r < probSpike) {
        gameMap[1][col] = charFire;
        hazardCooldown = cooldownTime;
    }
    else if (r < probStalactite) {
        gameMap[0][col] = charStalactite;
        hazardCooldown = cooldownTime;
    }}

void drawMenu() {
  if (!gameChanged) return;
  lcd.setCursor(0, 0); lcd.print("ENDLESS RUNNER");
  lcd.setCursor(0, 1);
  
  if (menuSelection == menuOptionStart) lcd.print("> START         ");
  else if (menuSelection == menuOptionScores) lcd.print("> SCORES        ");
  else if (menuSelection == menuOptionAbout) lcd.print("> ABOUT CREATOR ");
  
  gameChanged = false;}

void drawGame() {
  for(int r = 0; r < lcdRows; r++) {
    lcd.setCursor(0, r);
    for(int c = 0; c < lcdCols; c++) {
      if (c == playerColumn && r == playerRow) {
        lcd.write((byte)charPlayer);
      } else {
        lcd.write(gameMap[r][c]);
      }
    }
  }
  lcd.setCursor(scoreCol, 0); lcd.print(gameScore);}

void drawGameOver() {
  lcd.setCursor(0, 0); lcd.print("GAME OVER!      ");
  lcd.setCursor(0, 1); lcd.print("Score: "); lcd.print(gameScore);}

void showScores(unsigned long now) {
  int page = (now / scorePageTime) % totalScorePages;
  static int lastPage = -1;
  
  if (page != lastPage) {
      lcd.clear();
      lastPage = page;
      if (page == 0) {
          lcd.setCursor(0,0); 
          lcd.print("1."); 
          printScore(eepromStartAddress, 1);
          lcd.setCursor(0,1); 
          lcd.print("2."); 
          printScore(eepromStartAddress + entrySize, 2);
      } else {
          lcd.setCursor(0,0); 
          lcd.print("3."); 
          printScore(eepromStartAddress + (entrySize * 2), 3);
      }
  }}

void showAbout(unsigned long now) {
  int page = (now / aboutPageTime) % totalAboutPages; 
  static int lastPage = -1;

  if (page != lastPage) {
    lcd.clear();
    lastPage = page;
    
    lcd.setCursor(0, 0); 
    lcd.print("Sescu Matei");

    lcd.setCursor(0, 1);
    if (page == aboutPageIndexRobotics) {
      lcd.print("robotics"); 
    } else {
      lcd.print("enthusiast");
    }
  }}

void printScore(int addr, int rank) {
  char name[nameLen];
  int score;
  EEPROM.get(addr, name);
  EEPROM.get(addr + nameLen, score);
  
  if (name[0] < asciiMin || name[0] > asciiMax) lcd.print("???");
  else lcd.print(name);
  lcd.print(" "); lcd.print(score);}

void playTone(int freq, int dur) {
  tone(buzzerPin, freq);
  toneEnd = millis() + dur;}

void resetHighScores() {
  lcd.clear();
  lcd.print("Formatting...");
  EEPROM.put(eepromResetCodeAddress, eepromResetCode);
  for(int i = 0; i < highScoreCount; i++) {
    int addr = eepromStartAddress + (i * entrySize);
    char name[nameLen] = "CPU";
    int score = 0;
    EEPROM.put(addr, name);
    EEPROM.put(addr + nameLen, score);
  }}

void saveScore(int newScore) {
  int scores[highScoreCount];
  
  for(int i = 0; i < highScoreCount; i++) {
    int val = 0;
    EEPROM.get(eepromStartAddress + (i * entrySize) + nameLen, val);
    if(val < 0) val = 0;
    scores[i] = val;
  }

  if (newScore <= scores[highScoreCount - 1]) return;

  scores[highScoreCount - 1] = newScore;
  for(int i = 0; i < highScoreCount - 1; i++) {
    for(int j = 0; j < highScoreCount - 1 - i; j++) {
      if(scores[j] < scores[j + 1]) {
        int temp = scores[j];
        scores[j] = scores[j + 1];
        scores[j + 1] = temp;
      }
    }
  }

  for(int i = 0; i < highScoreCount; i++) {
    int addr = eepromStartAddress + (i * entrySize);
    char name[nameLen] = "YOU";
    EEPROM.put(addr, name);
    EEPROM.put(addr + nameLen, scores[i]);
  }}