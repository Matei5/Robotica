
/*
  The following program reads analog inputs from 3 pins that
  represent the red, green and blue values of a RGB LED. The
  brightness is set using PWM output pins. The values update 
  every second, and the current readings are printed to the
  serial monitor.
*/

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

    // redValue = map(analogRead(redValueReadingPin), 0, 1023, 0, 255);
    // greenValue = map(analogRead(greenValueReadingPin), 0, 1023, 0, 255);
    // blueValue = map(analogRead(blueValueReadingPin), 0, 1023, 0, 255);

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
