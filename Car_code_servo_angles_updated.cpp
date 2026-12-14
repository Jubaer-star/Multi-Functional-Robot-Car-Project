#include <Servo.h>
#include <SoftwareSerial.h>

// =========================
// BLUETOOTH
// =========================
const int bluetoothRX = 12;
const int bluetoothTX = 13;

SoftwareSerial Bluetooth(bluetoothRX, bluetoothTX);


// =========================
// ULTRASONIC SENSOR
// =========================
const int trigPin = 3;
const int echoPin = 2;


// =========================
// LDR + LEDs
// =========================
const int ldrPin = A0;

const int headlightLED = A2;
const int greenLED     = A3;
const int redLED       = A4;


// =========================
// MOTOR DRIVER
// =========================
const int ENA = 11;
const int IN1 = 10;
const int IN2 = 9;

const int IN3 = 8;
const int IN4 = 7;
const int ENB = 6;


// =========================
// SERVO
// =========================
const int servoPin = 5;

Servo scannerServo;


// =========================
// SETTINGS
// =========================
const int safeDistance   = 40;
const int motorSpeed     = 180;
const int lightThreshold = 20;


// =========================
// AUTO MODE SETTINGS
// =========================

// Servo is physically reversed/upside-down
// So these positions are adjusted accordingly.

const int FRONT = 90;
const int LEFT  = 40;
const int RIGHT = 140;


// Approximate values
// These depend on your car's speed.

const int reverseTime = 500;   // approximately 18 cm
const int turn180Time = 1000;   // approximately 180 degree


// =========================
// VARIABLES
// =========================

char command = 'S';

bool autoMode = false;
bool manualLight = false;


// =====================================================
// SETUP
// =====================================================

void setup()
{
  Serial.begin(9600);
  Bluetooth.begin(9600);

  // Ultrasonic
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // LEDs
  pinMode(headlightLED, OUTPUT);
  pinMode(greenLED, OUTPUT);
  pinMode(redLED, OUTPUT);

  // Motor driver
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  // Servo
  scannerServo.attach(servoPin);

  // Servo starts facing front
  scannerServo.write(FRONT);
  delay(500);

  // Start in manual mode
  autoMode = false;

  updateModeLEDs();

  stopCar();

  Serial.println("Multifunctional Car Started");
  Serial.println("Manual Mode");
}


// =====================================================
// MAIN LOOP
// =====================================================

void loop()
{
  // Read Bluetooth commands
  readBluetooth();

  // Automatic headlight
  updateHeadlight();


  // Select mode
  if (autoMode)
  {
    autoDrive();
  }
  else
  {
    manualDrive();
  }
}


// =====================================================
// BLUETOOTH COMMAND
// =====================================================

void readBluetooth()
{
  if (Bluetooth.available())
  {
    command = Bluetooth.read();

    Serial.print("Command: ");
    Serial.println(command);


    // =========================
    // MANUAL MODE
    // =========================

    if (command == 'M' || command == 'm')
    {
      autoMode = false;

      stopCar();

      scannerServo.write(FRONT);

      updateModeLEDs();

      Serial.println("MANUAL MODE");
    }


    // =========================
    // AUTO MODE
    // =========================

    else if (command == 'A' || command == 'a')
    {
      autoMode = true;

      stopCar();

      scannerServo.write(FRONT);

      updateModeLEDs();

      Serial.println("AUTO MODE");
    }


    // =========================
    // HEADLIGHT TOGGLE
    // =========================

    else if (command == 'X' || command == 'x')
    {
      manualLight = !manualLight;

      Serial.print("Manual Light: ");

      if (manualLight)
      {
        Serial.println("ON");
      }
      else
      {
        Serial.println("OFF");
      }
    }
  }
}


// =====================================================
// MANUAL MODE
// =====================================================

void manualDrive()
{
  long frontDistance = getDistance();


  // =========================
  // FORWARD
  // =========================

  if (command == 'F' || command == 'f')
  {
    // Stop if obstacle is too close
    if (frontDistance <= safeDistance)
    {
      stopCar();

      Serial.println("Obstacle! Forward blocked.");
    }
    else
    {
      moveForward();
    }
  }


  // =========================
  // BACKWARD
  // =========================

  else if (command == 'B' || command == 'b')
  {
    moveBackward();
  }


  // =========================
  // LEFT
  // =========================

  else if (command == 'L' || command == 'l')
  {
    turnLeft();
  }


  // =========================
  // RIGHT
  // =========================

  else if (command == 'R' || command == 'r')
  {
    turnRight();
  }


  // =========================
  // STOP
  // =========================

  else if (command == 'S' || command == 's')
  {
    stopCar();
  }
}


// =====================================================
// AUTO MODE
// =====================================================

void autoDrive()
{
  // ---------------------------------
  // Check FRONT
  // ---------------------------------

  scannerServo.write(FRONT);
  delay(80);

  long frontDistance = getDistance();


  // ---------------------------------
  // FRONT IS CLEAR
  // ---------------------------------

  if (frontDistance > safeDistance)
  {
    moveForward();

    return;
  }


  // ---------------------------------
  // FRONT OBSTACLE FOUND
  // ---------------------------------

  stopCar();
  delay(200);


  // ---------------------------------
  // SCAN LEFT
  // ---------------------------------

  scannerServo.write(LEFT);
  delay(500);

  long leftDistance = getDistance();

  scannerServo.write(FRONT);
  delay(300);

  // ---------------------------------
  // SCAN RIGHT
  // ---------------------------------

  scannerServo.write(RIGHT);
  delay(500);

  long rightDistance = getDistance();


  // ---------------------------------
  // RETURN SERVO TO FRONT
  // ---------------------------------

  scannerServo.write(FRONT);
  delay(300);


  // ---------------------------------
  // PRINT DISTANCES
  // ---------------------------------

  Serial.print("Front: ");
  Serial.print(frontDistance);

  Serial.print(" cm | Left: ");
  Serial.print(leftDistance);

  Serial.print(" cm | Right: ");
  Serial.print(rightDistance);

  Serial.println(" cm");


  // =================================================
  // BOTH LEFT AND RIGHT BLOCKED
  // =================================================

  if (leftDistance <= safeDistance &&
      rightDistance <= safeDistance)
  {
    Serial.println("ALL SIDES BLOCKED");


    // ---------------------------------
    // MOVE BACKWARD
    // ---------------------------------

    stopCar();
    delay(200);

    Serial.println("Moving backward approximately 18 cm");

    moveBackward();

    delay(reverseTime);

    stopCar();

    delay(200);


    // ---------------------------------
    // TURN 180 DEGREE
    // ---------------------------------

    Serial.println("Turning 180 degrees");

    turnRight();

    delay(turn180Time);

    stopCar();

    delay(300);


    // ---------------------------------
    // SERVO FRONT
    // ---------------------------------

    scannerServo.write(FRONT);

    delay(300);

    return;
  }


  // =================================================
  // LEFT HAS MORE SPACE
  // =================================================

  if (leftDistance > rightDistance)
  {
    Serial.println("More space on LEFT");

    turnLeft();

    delay(450);

    stopCar();

    delay(200);

    return;
  }


  // =================================================
  // RIGHT HAS MORE SPACE
  // =================================================

  if (rightDistance > leftDistance)
  {
    Serial.println("More space on RIGHT");

    turnRight();

    delay(450);

    stopCar();

    delay(200);

    return;
  }


  // =================================================
  // BOTH DISTANCES ARE SAME
  // =================================================

  Serial.println("Same distance - turning RIGHT");

  turnRight();

  delay(450);

  stopCar();

  delay(200);
}


// =====================================================
// ULTRASONIC DISTANCE
// =====================================================

long getDistance()
{
  digitalWrite(trigPin, LOW);

  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);

  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);


  long duration = pulseIn(echoPin, HIGH, 30000);


  // If no echo
  if (duration == 0)
  {
    return 400;
  }


  long distance = duration * 0.034 / 2;


  return distance;
}


// =====================================================
// MOVE FORWARD
// =====================================================

void moveForward()
{
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
}


// =====================================================
// MOVE BACKWARD
// =====================================================

void moveBackward()
{
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
}


// =====================================================
// TURN LEFT
// =====================================================

void turnLeft()
{
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
}


// =====================================================
// TURN RIGHT
// =====================================================

void turnRight()
{
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
}


// =====================================================
// STOP CAR
// =====================================================

void stopCar()
{
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}


// =====================================================
// MODE LED
// =====================================================

void updateModeLEDs()
{
  if (autoMode)
  {
    // AUTO = RED
    digitalWrite(redLED, HIGH);
    digitalWrite(greenLED, LOW);
  }
  else
  {
    // MANUAL = GREEN
    digitalWrite(greenLED, HIGH);
    digitalWrite(redLED, LOW);
  }
}


// =====================================================
// HEADLIGHT
// =====================================================
// =====================================================
// AUTOMATIC HEADLIGHT - DARKNESS ONLY
// =====================================================

void updateHeadlight()
{
  int lightValue = analogRead(ldrPin);

  Serial.print("LDR Value: ");
  Serial.println(lightValue);

  // Only turn ON in complete darkness
  if (lightValue < lightThreshold)
  {
    digitalWrite(headlightLED, HIGH);
  }
  else
  {
    digitalWrite(headlightLED, LOW);
  }
}