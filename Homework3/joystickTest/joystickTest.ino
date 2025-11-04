const int joystickButtonPin = 2;
const int xPin = A0;
const int yPin = A1;

//these need to be adjusted based on each joystick
const int maxX = 1010;
const int minX = 0;
const int maxY = 1000;
const int minY = 0;
const int maxPossibleValue = 1023;
const int xMinThreshold = 490;
const int xMaxThreshold = 515;
const int yMinThreshold = 495;
const int yMaxThreshold = 515;
const int axisMiddle = 512;
int xValue = 0;
int yValue = 0;
int buttonState = 0;
float rightPercentage = 0;
float leftPercentage = 0;
float upPercentage = 0;
float downPercentage = 0;

void setup() {
pinMode(joystickButtonPin, INPUT_PULLUP);
pinMode(xPin, INPUT);
pinMode(yPin, INPUT);
Serial.begin(9600);
}
void checkXDirection() {
if (xValue >= xMaxThreshold) {
leftPercentage = 0;
if (xValue >= maxX)
xValue = maxPossibleValue;
rightPercentage = ((float)(xValue - axisMiddle) * 100.0) / (maxPossibleValue - axisMiddle); //what percentage
have we moved in respect to the middle of the joystick
}
else if (xValue <= xMinThreshold) {
rightPercentage = 0;

Introduction to Robotics 9 Laboratory no. 4

Unibuc Robotics 2025 - 2026

leftPercentage = ((float)(axisMiddle - xValue) * 100.0) / axisMiddle;
}
else {
leftPercentage = 0;
rightPercentage = 0;
}
}
void checkYDirection() {
// TODO: complete with your code here
}
void loop() {
xValue = analogRead(xPin);
yValue = analogRead(yPin);
buttonState = !digitalRead(joystickButtonPin);
checkXDirection();
checkYDirection();
printValues();
delay(100);
}

void printValues() {
// Serial.print("X: ");
// Serial.print(xValue);
// Serial.print(" | Y: ");
// Serial.println(yValue);
Serial.print("Right: ");
Serial.print(rightPercentage);
Serial.print("% | Left: ");
Serial.print(leftPercentage);
Serial.print("% | Up: ");
Serial.print(upPercentage);
Serial.print("% | Down: ");
Serial.print(downPercentage);
Serial.print("% | Button: ");
Serial.println(buttonState);
}