/*
  Homework #3 - Home Alarm System

  This program simulates a basic home alarm system.
  The user can arm or disarm it through the Serial Monitor.
  When armed, it watches for movement (ultrasonic sensor).
  If detected, triggers alarm.
  When disarmed, it watches for low light (photoresistor). 
  If detected, arms the system.
*/

// pin assignments
const int redLedPin = 7;
const int greenLedPin = 8;
const int buzzerPin = 11;
const int trigPin = 9;
const int echoPin = 10;
const int ldrPin = A0;

// time constants in milliseconds
const unsigned long oneSecond = 1000;
const unsigned long armDelayMs = 3 * oneSecond; // delay before system arms
const unsigned long alarmDelayMs = 3 * oneSecond; // time before buzzer sounds
const unsigned long blinkIntervalMs = 200; // blink speed for red LED
const unsigned long baselineSampleTime = 3000; // how long to collect baseline data

// ultrasonic constants
const unsigned long echoTimeout = 20000; // prevents blocking if no signal
const float microsecondsPerCm = 58.0; // used to convert echo time to distance

// darkness auto-arm timing
const unsigned long minDarkDurationMs = 2000;

// states of the system and user input
enum SystemState { 
  disarmed, 
  armed, 
  inSettings };

enum InputState {
  none,
  enterPassword,
  setSensitivity,
  setLightThreshold,
  setBuzzerFrequency,
  setSystemName,
  oldPassword,
  newPassword
};

// configuration values
struct SystemSettings {
  char systemName[32] = "My Home Alarm";
  char password[32] = "1234";
  int lightThreshold = 50; // below this value, system auto-arms (dark)
  int ultrasonicSensitivity = 8; // cm difference that counts as movement
  int buzzerFrequency = 2000; // Hz of alarm tone
  unsigned long buzzerPeriod = 500; // total beep cycle
  unsigned long buzzerPulse = 60; // portion of cycle the buzzer stays on
};

SystemSettings settings;

// alarm-related variables
struct AlarmState {
  bool active = false;
  unsigned long triggeredAt = 0; // time intrusion was detected
  unsigned long lastBlink = 0; // last time LED switched
  bool redLedOn = false;
  bool buzzerOn = false;
};

AlarmState alarm;

// ultrasonic calibration data
struct UltrasonicBaseline {
  bool ready = false;
  unsigned long startTime = 0;
  float distanceSum = 0;
  unsigned int samples = 0;
  float averageDistance = 0;
};

UltrasonicBaseline baseline;

SystemState systemState = disarmed;
InputState inputState = none;

String serialBuffer = "";

void setup() {
  pinMode(redLedPin, OUTPUT);
  pinMode(greenLedPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(ldrPin, INPUT);

  digitalWrite(redLedPin, LOW);
  digitalWrite(greenLedPin, HIGH);

  Serial.begin(9600);

  Serial.println();
  Serial.println("================================");
  Serial.print("Booting ");
  Serial.println(settings.systemName);
  Serial.println("================================");
  Serial.println("Collecting baseline distance data...");

  baseline.startTime = millis();
}

// measure distance using ultrasonic sensor
float readUltrasonicDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, echoTimeout);
  if (duration == 0) return -1;

  return duration / microsecondsPerCm;
}

// build a stable reference distance at startup
void collectBaselineDistance() {
  unsigned long now = millis();
  if (now - baseline.startTime <= baselineSampleTime) {
    float distance = readUltrasonicDistance();
    if (distance > 0 && distance < 400) {
      baseline.distanceSum += distance;
      baseline.samples++;
    }
  } else if (!baseline.ready && baseline.samples > 0) {
    baseline.averageDistance = baseline.distanceSum / baseline.samples;
    baseline.ready = true;
    Serial.print("Baseline distance: ");
    Serial.print(baseline.averageDistance);
    Serial.println(" cm");
    Serial.println("System ready for use.");
    showDisarmedMenu();
  }
}

// show menu when system is disarmed
void showDisarmedMenu() {
  Serial.println();
  Serial.println("System: DISARMED");
  Serial.println("1. Arm System");
  Serial.println("2. Test Alarm");
  Serial.println("3. Settings");
  Serial.print("Select option: ");
}

// show menu when system is armed
void showArmedMenu() {
  Serial.println();
  if (alarm.active) {
    Serial.println("System: ARMED — ALARM ACTIVE");
    Serial.println("Enter password to disarm: ");
  } else {
    Serial.println("System: ARMED");
    Serial.println("1. Disarm System");
    Serial.print("Select option: ");
  }
}

// show menu for settings adjustments
void showSettingsMenu() {
  Serial.println();
  Serial.println("Settings Menu:");
  Serial.print("System Name: "); Serial.println(settings.systemName);
  Serial.print("Ultrasonic Sensitivity (cm): "); Serial.println(settings.ultrasonicSensitivity);
  Serial.print("Light Threshold: "); Serial.println(settings.lightThreshold);
  Serial.print("Buzzer Frequency (Hz): "); Serial.println(settings.buzzerFrequency);
  Serial.print("Beep Period (ms): "); Serial.println(settings.buzzerPeriod);
  Serial.print("Beep Pulse (ms): "); Serial.println(settings.buzzerPulse);
  Serial.println("1. Set Ultrasonic Sensitivity");
  Serial.println("2. Set Light Threshold");
  Serial.println("3. Set Buzzer Frequency");
  Serial.println("4. Set System Name");
  Serial.println("5. Change Password");
  Serial.println("0. Back");
  Serial.print("Select option: ");
}

// activate system after short delay
void armSystem() {
  Serial.println("System will arm in 3 seconds...");
  delay(armDelayMs);
  systemState = armed;
  digitalWrite(greenLedPin, LOW);
  digitalWrite(redLedPin, HIGH);
  Serial.println("System armed.");
  showArmedMenu();
}

// return to disarmed mode and reset alarm
void disarmSystem() {
  stopAlarm();
  systemState = disarmed;
  digitalWrite(redLedPin, LOW);
  digitalWrite(greenLedPin, HIGH);
  Serial.println("System disarmed.");
  showDisarmedMenu();
}

// start alarm process after detecting intrusion
void triggerAlarm(bool manualTest = false) {
  alarm.active = true;
  alarm.triggeredAt = millis();
  
  if (manualTest) {
    systemState  = armed;
    Serial.println("Alarm test activated. Enter password to stop alarm:");
  } else {
    Serial.println("Intrusion detected. Enter password to stop alarm:");
  }

  inputState = enterPassword;
}

// stop alarm behavior and reset flags
void stopAlarm() {
  alarm.active = false;
  noTone(buzzerPin);
  digitalWrite(redLedPin, LOW);
  alarm.redLedOn = false;
  alarm.buzzerOn = false;
}

// check sensor readings to detect movement or darkness
void checkForIntrusion() {
  if (systemState != armed) return;
  if (!baseline.ready) return;

  float distance = readUltrasonicDistance();
  if (distance <= 0 || distance > 400) return;

  float change = abs(distance - baseline.averageDistance);

  if (change >= settings.ultrasonicSensitivity && !alarm.active) {
    triggerAlarm();
  }
}
// manage blinking and buzzer pattern when alarm is active
void updateAlarmPattern() {
  if (!alarm.active) return;
  unsigned long now = millis();

  if (now - alarm.lastBlink >= blinkIntervalMs) {
    alarm.lastBlink = now;
    alarm.redLedOn = !alarm.redLedOn;
    digitalWrite(redLedPin, alarm.redLedOn ? HIGH : LOW);
  }

  if (now - alarm.triggeredAt >= alarmDelayMs) {
    unsigned long cyclePosition = now % settings.buzzerPeriod;
    bool beepOn = cyclePosition < settings.buzzerPulse;

    if (beepOn && !alarm.buzzerOn) {
      tone(buzzerPin, settings.buzzerFrequency);
      alarm.buzzerOn = true;
    } else if (!beepOn && alarm.buzzerOn) {
      noTone(buzzerPin);
      alarm.buzzerOn = false;
    }
  }
}

// read a line of text from Serial Monitor
bool readSerialLine(String &out) { // needed when reading password or name
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      out = serialBuffer;
      serialBuffer = "";
      return true;
    }
    if (serialBuffer.length() < 32) serialBuffer += c;
  }
  return false;
}

void autoArmOnDarkness() {
  if (systemState != disarmed) return;
  if (!baseline.ready) return;

  int light = analogRead(ldrPin);
  static unsigned long darkSince = 0;

  if (light < settings.lightThreshold) {
    if (darkSince == 0) darkSince = millis();
    if (millis() - darkSince >= minDarkDurationMs) {
      Serial.println("Darkness detected. Auto arming.");
      armSystem();
      darkSince = 0;
    }
  } else {
    darkSince = 0;
  }
}


// handle all input from Serial Monitor
void handleSerialCommands() {
  String input;
  if (!readSerialLine(input)) return;
  input.trim();
  if (input.length() == 0) return;

  if (systemState == disarmed) {
    if (input == "1") armSystem();
    else if (input == "2") triggerAlarm(true);
    else if (input == "3") { systemState = inSettings; showSettingsMenu(); }
    else Serial.println("Invalid option.");
  }

  else if (systemState == armed) {
  if (alarm.active) {
    // only accept password while alarm is active
    if (input.equals(settings.password)) {
      disarmSystem();
      inputState = none;
    } else {
      Serial.println("Password incorrect, try again: ");
    }
  } else {
    // no active alarm: normal armed menu
    if (input == "1") {
      inputState = enterPassword;
      Serial.println();
      Serial.println("Enter password to disarm:");
    } else if (inputState == enterPassword) {
      if (input.equals(settings.password)) {
        disarmSystem();
        inputState = none;
      } else {
        Serial.println("Password incorrect, try again: ");
      }
    } else {
      Serial.println("Invalid option.");
      Serial.print("Select option: ");
    }
  }
}

  else if (systemState == inSettings) {
    handleSettingsInput(input);
  }
}

// print prompt for user input
void promptUser(const char *message) {
  Serial.println();
  Serial.println(message);
}

// read and interpret settings menu choice
void handleSettingsInput(String input) {
  if (inputState == none) {
    if (input == "1") { inputState = setSensitivity; promptUser("Enter new sensitivity (cm): "); }
    else if (input == "2") { inputState = setLightThreshold; promptUser("Enter new light threshold:"); }
    else if (input == "3") { inputState = setBuzzerFrequency; promptUser("Enter new buzzer frequency (Hz): "); }
    else if (input == "4") { inputState = setSystemName; promptUser("Enter new system name: "); }
    else if (input == "5") { inputState = oldPassword; promptUser("Enter current password: "); }
    else if (input == "0") { systemState = disarmed; Serial.println("Returning to main menu."); showDisarmedMenu(); }
    else Serial.println("Invalid option.");
    return;
  }
  applySettingsChange(input);
}

// apply user changes to settings
void applySettingsChange(String input) {
  switch (inputState) {
    case setSensitivity:
      settings.ultrasonicSensitivity = input.toInt();
      Serial.println("Ultrasonic sensitivity updated.");
      showSettingsMenu();
      break;

    case setLightThreshold:
      settings.lightThreshold = input.toInt();
      Serial.println("Light threshold updated.");
      showSettingsMenu();
      break;

    case setBuzzerFrequency:
      settings.buzzerFrequency = input.toInt();
      Serial.println("Buzzer frequency updated.");
      showSettingsMenu();
      break;

    case setSystemName:
      input.toCharArray(settings.systemName, sizeof(settings.systemName));
      Serial.println("System name updated.");
      showSettingsMenu();
      break;

    case oldPassword:
      if (input.equals(settings.password)) {
        inputState = newPassword;
        promptUser("Enter new password:");
        return;
      } else {
        Serial.println("Incorrect password.");
        showSettingsMenu();
      }
      break;

    case newPassword:
      input.toCharArray(settings.password, sizeof(settings.password));
      Serial.println("Password changed.");
      showSettingsMenu();
      break;

    default:
      break;
  }

  inputState = none;
}


// main loop
void loop() {
  if (!baseline.ready) collectBaselineDistance();
  autoArmOnDarkness();
  handleSerialCommands();
  checkForIntrusion();
  updateAlarmPattern();
}
