#define CUSTOM_SETTINGS
#define INCLUDE_GAMEPAD_MODULE
#include <DabbleESP32.h>

// Motor A (Left) - Exact connections requested
#define IN1 5
#define IN2 18

// Motor B (Right) - Exact connections requested
#define IN3 19
#define IN4 21

// Ultrasonic Sensor
const int trigPin = 12;
const int echoPin = 13;

// Variables for Ultrasonic Sensor
long duration;
int distance;
const int stopDistance = 15; // Stop if object is closer than 15 cm

void setup() {
  Serial.begin(115200);
  
  // Set Dabble Bluetooth Name
  Dabble.begin("Robosmashers_Bot"); 
  Serial.println("Dabble Bluetooth Started! Ready to pair.");

  // Set Motor pins as outputs
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // Set Ultrasonic pins
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  
  // Ensure motors are off at start
  stopMotors();
}

void loop() {
  Dabble.processInput(); // Refresh data from Dabble app
  
  // 1. Check distance using Ultrasonic Sensor
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  duration = pulseIn(echoPin, HIGH);
  distance = duration * 0.034 / 2; // cm

  // 2. Read Accelerometer Data from Dabble Gamepad
  // In Accelerometer mode, tilt maps to X and Y axes (-7 to 7)
  float xVal = GamePad.getXaxisData();
  float yVal = GamePad.getYaxisData();
  
  // 3. Execute Movement & Collision Avoidance Logic
  // A threshold of 3.0 prevents the bot from moving when the phone is slightly tilted
  if (yVal > 3.0) { 
    if (distance > 0 && distance <= stopDistance) {
      stopMotors();
      Serial.println("Obstacle detected! Stopping.");
    } else {
      moveForward();
    }
  } 
  else if (yVal < -3.0) { 
    moveBackward();
  } 
  else if (xVal > 3.0) { 
    turnRight();
  } 
  else if (xVal < -3.0) { 
    turnLeft();
  } 
  else {
    stopMotors(); 
  }
  
  delay(10); // Small delay for stability
}

// --- Motor Control Functions ---

void moveForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void moveBackward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void turnLeft() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH); // Left motor backward
  digitalWrite(IN3, HIGH); // Right motor forward
  digitalWrite(IN4, LOW);
}

void turnRight() {
  digitalWrite(IN1, HIGH); // Left motor forward
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH); // Right motor backward
}

void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}
