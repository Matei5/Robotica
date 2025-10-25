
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

const int minInOutValue = 0;
const int maxInValue = 1023;
const int maxOutValue = 255;
const int analogInOutRatio = 4;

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

  redValue = map(analogRead(redValueReadingPin), minInOutValue, maxInValue, minInOutValue, maxOutValue);
  greenValue = map(analogRead(greenValueReadingPin), minInOutValue, maxInValue, minInOutValue, maxOutValue);
  blueValue = map(analogRead(blueValueReadingPin), minInOutValue, maxInValue, minInOutValue, maxOutValue);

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
  
}
