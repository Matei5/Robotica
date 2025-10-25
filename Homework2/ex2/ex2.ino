
/*
  This program controls a set of traffic lights for cars and pedestrians.
  It includes:
  - Interrupt-based button input for pedestrians.
  - Delay before transition (cars get 8 seconds to clear).
  - Timed light changes for both car and pedestrian phases.
  - Audible buzzer during walk and warning phases.
  - 7-segment display countdown for each active phase.

  This works with common-anode 7-segment display.
*/

const int carTrafficLightRedPin = 3;
const int carTrafficLightYellowPin = 4;
const int carTrafficLightGreenPin = 5;
const int pedestrianTrafficLightRedPin = 7;
const int pedestrianTrafficLightGreenPin = 8;

const int buzzerPin = 6;
const int buttonPin = 2;

const int sevenSegmentAPin = A1;
const int sevenSegmentBPin = A0;
const int sevenSegmentCPin = 12;
const int sevenSegmentDPin = A4;
const int sevenSegmentEPin = A5; 
const int sevenSegmentFPin = A2; 
const int sevenSegmentGPin = A3;

// 7-segment configuration
const int NUM_SEGMENTS = 7;
const int NUM_DIGITS   = 1        ;
const int FIRST_SEGMENT = 0;

const int segPins[7] = {
  sevenSegmentAPin, 
  sevenSegmentBPin, 
  sevenSegmentCPin,
  sevenSegmentDPin, 
  sevenSegmentEPin, 
  sevenSegmentFPin, 
  sevenSegmentGPin
};

// Patterns for digits 0–9 (common-cathode logic)
const int digits[10][7] = {
  {HIGH,HIGH,HIGH,HIGH,HIGH,HIGH,LOW},  // 0
  {LOW, HIGH,HIGH,LOW, LOW, LOW, LOW},  // 1
  {HIGH,HIGH,LOW, HIGH,HIGH,LOW, HIGH}, // 2
  {HIGH,HIGH,HIGH,HIGH,LOW, LOW, HIGH}, // 3
  {LOW, HIGH,HIGH,LOW, LOW, HIGH,HIGH}, // 4
  {HIGH,LOW, HIGH,HIGH,LOW, HIGH,HIGH}, // 5
  {HIGH,LOW, HIGH,HIGH,HIGH,HIGH,HIGH}, // 6
  {HIGH,HIGH,HIGH,LOW, LOW, LOW, LOW},  // 7
  {HIGH,HIGH,HIGH,HIGH,HIGH,HIGH,HIGH}, // 8
  {HIGH,HIGH,HIGH,HIGH,LOW, HIGH,HIGH}  // 9
};

// Time variables
unsigned long now;
unsigned long prevTime;
unsigned long intervalTime;

// Time constants (milliseconds)
const unsigned long oneSecond = 1000;
const unsigned long ceilBiasMs = oneSecond - 1;
const unsigned long debounceMs = 40;
const unsigned long yellowMs = 3 * oneSecond;
const unsigned long walkMs = 8 * oneSecond;
const unsigned long pressDelayMs = 8 * oneSecond;
const unsigned long warnMs = 4 * oneSecond;
const unsigned long beepPeriodMs = 500;
const unsigned long beepPulseMs = 50;
const unsigned long warnBlinkPeriodMs = 200;
const int timeEnded = 0;
unsigned long lastBeepAt = 0;
unsigned long lastBlinkAndBeepAt = 0;

// State machine
int currentSystemState = 1;
const int carsGoState = 1;
const int transitionCarsToPedestriansState = 2;
const int pedestriansGoState = 3;
const int transitionPedestriansToCarsWarningState = 4;

// Button flags
volatile bool buttonPressedFlag = false;
unsigned long lastDebounceAt = 0;
bool afterPressWait = false;
unsigned long afterPressWaitAt = 0;

// Interrupt function
void buttonPressed(){
  buttonPressedFlag = true;
}

void setup() {
  pinMode(carTrafficLightRedPin, OUTPUT);
  pinMode(carTrafficLightYellowPin, OUTPUT);
  pinMode(carTrafficLightGreenPin, OUTPUT);
  pinMode(pedestrianTrafficLightRedPin, OUTPUT);
  pinMode(pedestrianTrafficLightGreenPin, OUTPUT);

  pinMode(buzzerPin, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);

  pinMode(sevenSegmentAPin, OUTPUT);
  pinMode(sevenSegmentBPin, OUTPUT);
  pinMode(sevenSegmentCPin, OUTPUT);
  pinMode(sevenSegmentDPin, OUTPUT);
  pinMode(sevenSegmentEPin, OUTPUT);
  pinMode(sevenSegmentFPin, OUTPUT);
  pinMode(sevenSegmentGPin, OUTPUT);

  Serial.begin(9600);

  // Interrupt triggers when button is pressed
  attachInterrupt(digitalPinToInterrupt(buttonPin), buttonPressed, FALLING);
}

// Show the digit d on the 7-segment display
void displayDigit(int d) {
  for (int i = FIRST_SEGMENT; i < NUM_SEGMENTS; i++) {
    digitalWrite(segPins[i], digits[d][i]);
  }
}

// Show countdown in seconds
void showCountdown(unsigned long startMs, unsigned long durationMs) {
  const unsigned long t = millis();
  const unsigned long elapsed = t - startMs;
  const unsigned long leftMs = (elapsed >= durationMs) ? timeEnded : (durationMs - elapsed);
  unsigned long secs = (leftMs + ceilBiasMs) / oneSecond;  // ceil
  Serial.println(secs);  
  displayDigit(secs);
}

// State 1: Cars go, pedestrians wait
void state1(){
  digitalWrite(carTrafficLightRedPin, LOW);
  digitalWrite(carTrafficLightYellowPin, LOW);
  digitalWrite(carTrafficLightGreenPin, HIGH);
  digitalWrite(buzzerPin, LOW);
  digitalWrite(pedestrianTrafficLightRedPin, HIGH);
  digitalWrite(pedestrianTrafficLightGreenPin, LOW);

  digitalWrite(sevenSegmentAPin, LOW);
  digitalWrite(sevenSegmentBPin, LOW);
  digitalWrite(sevenSegmentCPin, LOW);
  digitalWrite(sevenSegmentDPin, LOW);
  digitalWrite(sevenSegmentEPin, LOW);
  digitalWrite(sevenSegmentFPin, LOW);
  digitalWrite(sevenSegmentGPin, LOW);
}

// State 2: Transition – car yellow light
void state2(){
  showCountdown(prevTime, yellowMs);
  
  digitalWrite(carTrafficLightYellowPin, HIGH);
  digitalWrite(carTrafficLightGreenPin, LOW);
}

// State 3: Pedestrians walk
void state3(){
  showCountdown(prevTime, walkMs);

  digitalWrite(carTrafficLightRedPin, HIGH);
  digitalWrite(carTrafficLightYellowPin, LOW);
  digitalWrite(pedestrianTrafficLightRedPin, LOW);
  digitalWrite(pedestrianTrafficLightGreenPin, HIGH);

  // Buzzer beeps every half second
  if (now - lastBeepAt >= beepPeriodMs) {
    lastBeepAt = now;
    digitalWrite(buzzerPin, HIGH);
    intervalTime = now;
  }
  if (now - intervalTime >= beepPulseMs) {
    digitalWrite(buzzerPin, LOW);
  }
}

// State 4: Pedestrian warning
void state4(){

  showCountdown(prevTime, warnMs);

  // Blinking green and faster beeps
  if (now - lastBlinkAndBeepAt >= warnBlinkPeriodMs) {
    lastBlinkAndBeepAt = now;
    digitalWrite(buzzerPin, HIGH);
    digitalWrite(pedestrianTrafficLightGreenPin, LOW);
    intervalTime = now;
  }
  if (now - intervalTime >= beepPulseMs) {
    digitalWrite(buzzerPin, LOW);
    digitalWrite(pedestrianTrafficLightGreenPin, HIGH);
  }
  
}

void loop() {
  now = millis();

  if(currentSystemState == carsGoState){
    // handle press once and start the 8 s delay
    if (buttonPressedFlag) {
      buttonPressedFlag = false;
      if (now - lastDebounceAt >= debounceMs) {
        lastDebounceAt = now;
        afterPressWait = true;
        afterPressWaitAt = now;
      }
    }

    // check if 8 s have passed since the valid press
    if (afterPressWait && (now - afterPressWaitAt >= pressDelayMs)) {
      afterPressWait = false;
      currentSystemState = transitionCarsToPedestriansState;
      prevTime = now;
    }

    state1();
  }
  else if(currentSystemState == transitionCarsToPedestriansState){

    if(now - prevTime >= yellowMs){
      currentSystemState = pedestriansGoState;
      prevTime = now;
    }

    state2();
  }
  else if(currentSystemState == pedestriansGoState){

    if(now - prevTime >= walkMs){
      currentSystemState = transitionPedestriansToCarsWarningState;
      prevTime = now;
    }

    state3();
  }
  else if(currentSystemState == transitionPedestriansToCarsWarningState){

    if(now - prevTime >= warnMs){
      currentSystemState = carsGoState;
      buttonPressedFlag = false;
      prevTime = now;
    }

    state4();
  }
  
}
