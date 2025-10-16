
const int redPin = 9;
const int greenPin = 10;
const int bluePin = 11;

const int redValueReadingPin = A2;
const int greenValueReadingPin = A1;
const int blueValueReadingPin = A0;

const int analogInOutRatio = 4;

unsigned long prevTime;
unsigned long currTime;

int redValue;
int greenValue;
int blueValue;

void setup() {
  
  Serial.begin(9600);
  pinMode(redPin, OUTPUT);
  pinMode(greenPin, OUTPUT);
  pinMode(bluePin, OUTPUT);
}

void loop() {

  currTime = millis();

  if(currTime - prevTime >= 1000){

    redValue = analogRead(redValueReadingPin)/analogInOutRatio;
    greenValue = analogRead(greenValueReadingPin)/analogInOutRatio;
    blueValue = analogRead(blueValueReadingPin)/analogInOutRatio;

    Serial.println(currTime);
    Serial.print("Red: ");
    Serial.print(redValue);
    Serial.print("; Green: ");
    Serial.print(greenValue);
    Serial.print("; Blue: ");
    Serial.print(blueValue);
    Serial.println(";\n");

    analogWrite(redPin, redValue);
    analogWrite(greenPin, greenValue);
    analogWrite(bluePin, blueValue);

    prevTime = currTime;
  }
}
