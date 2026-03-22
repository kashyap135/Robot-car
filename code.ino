#include <Bluepad32.h>

#define ENA 14  // Speed control for left motors
#define ENB 27  // Speed control for right motors
#define IN1 26  // Left motors forward
#define IN2 25  // Left motors backward
#define IN3 33  // Right motors forward
#define IN4 32  // Right motors backward

GamepadPtr myGamepad = nullptr;
const int deadZone = 20;  // Increased dead zone for better control
const int maxSpeed = 255; // Full throttle!
const float turnFactor = 1.2; // Reduce steering sensitivity
void onGamepadConnected(GamepadPtr gp) {
  Serial.println("🎮 Gamepad connected!");
  myGamepad = gp;
}

void onGamepadDisconnected(GamepadPtr gp) {
  Serial.println("❌ Gamepad disconnected!");
  if (myGamepad == gp) {
    myGamepad = nullptr;
  }
  stopMotors();
}

void setup() {
  Serial.begin(115200);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  ledcSetup(0, 1000, 8);
  ledcSetup(1, 1000, 8);
  ledcAttachPin(ENA, 0);
  ledcAttachPin(ENB, 1);

  BP32.setup(onGamepadConnected, onGamepadDisconnected);
  Serial.println("🔍 Waiting for gamepad...");
  stopMotors();
}

void moveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed = constrain(leftSpeed, -maxSpeed, maxSpeed);
  rightSpeed = constrain(rightSpeed, -maxSpeed, maxSpeed);

  // Left Motor Control
  if (leftSpeed > 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  } else if (leftSpeed < 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
  }

  // Right Motor Control
  if (rightSpeed > 0) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else if (rightSpeed < 0) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
  } else {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
  }

  // Apply PWM speeds
  ledcWrite(0, abs(leftSpeed));
  ledcWrite(1, abs(rightSpeed));
}

void stopMotors() {
  ledcWrite(0, 0);
  ledcWrite(1, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void loop() {
  BP32.update();

  if (myGamepad && myGamepad->isConnected()) {
    int forwardBackward = myGamepad->axisY();   // Left stick Y for speed
    int leftRight = myGamepad->axisRX();        // Right stick X for steering

    // Apply dead zone & map values first
    forwardBackward = (abs(forwardBackward) > deadZone) ? map(forwardBackward, -512, 512, -maxSpeed, maxSpeed) : 0;
    leftRight = (abs(leftRight) > deadZone) ? map(leftRight, -512, 512, -maxSpeed, maxSpeed) : 0;

    // Calculate motor speeds
    int leftMotorSpeed = forwardBackward + (leftRight * turnFactor);
    int rightMotorSpeed = forwardBackward - (leftRight * turnFactor);

    // **Boost Speed During Turns**
    if (leftRight != 0) {
      leftMotorSpeed *= 1.1;  // Increase by 10%
      rightMotorSpeed *= 1.1; 
    }

    // Constrain motor speeds
    leftMotorSpeed = constrain(leftMotorSpeed, -maxSpeed, maxSpeed);
    rightMotorSpeed = constrain(rightMotorSpeed, -maxSpeed, maxSpeed);

    // Drive motors
    moveMotors(leftMotorSpeed, rightMotorSpeed);
  } else {
    stopMotors();
  }
}
