#include "motor_driver_a4988.h"

namespace {
constexpr int MAX_SPEED_MODE = 3;
constexpr int BASE_DELAY_US = 3600;
constexpr int MIN_DELAY_US = 1200;
constexpr int RAMP_STEP_US = 80;
}

MotorDriverA4988::MotorDriverA4988(uint8_t stepPin, uint8_t dirPin, float delayMultiplier)
    : stepPin(stepPin), dirPin(dirPin), delayMultiplier(delayMultiplier) {
  pinMode(stepPin, OUTPUT);
  pinMode(dirPin, OUTPUT);
  currentDelayUs = baseDelayUs();
}

int MotorDriverA4988::baseDelayUs() {
  return (int)(BASE_DELAY_US * delayMultiplier);
}

int MotorDriverA4988::minDelayUs() {
  return (int)(MIN_DELAY_US * delayMultiplier);
}

void MotorDriverA4988::setDirection(uint8_t direction) {
  const bool directionChanged = this->direction != direction;

  if (direction == UP) {
    digitalWrite(dirPin, HIGH);
    this->direction = UP;
  } else if (direction == DOWN) {
    digitalWrite(dirPin, LOW);
    this->direction = DOWN;
  }

  // Re-ramp after reversing to avoid instant high-speed direction changes.
  if (directionChanged) {
    currentDelayUs = baseDelayUs();
  }
}

uint8_t MotorDriverA4988::getDirection() {
    return direction;
}

void MotorDriverA4988::high() {
  digitalWrite(stepPin, HIGH);
}


void MotorDriverA4988::low() {
  digitalWrite(stepPin, LOW);
}

void MotorDriverA4988::setSpeed(int speed) {
  this->speed = constrain(speed, 1, MAX_SPEED_MODE);
}

int MotorDriverA4988::getSpeed() {
    return speed;
}

int MotorDriverA4988::getDelay() {
  // Higher speed mode means lower target delay between STEP pulses.
  int targetDelayUs = baseDelayUs() / speed;
  if (targetDelayUs < minDelayUs()) {
    targetDelayUs = minDelayUs();
  }

  // Gradually move toward target delay to provide a basic acceleration ramp.
  if (currentDelayUs > targetDelayUs) {
    currentDelayUs -= RAMP_STEP_US;
    if (currentDelayUs < targetDelayUs) {
      currentDelayUs = targetDelayUs;
    }
  } else if (currentDelayUs < targetDelayUs) {
    currentDelayUs += RAMP_STEP_US;
    if (currentDelayUs > targetDelayUs) {
      currentDelayUs = targetDelayUs;
    }
  }

  return currentDelayUs;
}

bool MotorDriverA4988::isRunning() {
  return is_running;
}

void MotorDriverA4988::setIsRunning(bool running) {
    is_running = running;
    if (!running) {
      currentDelayUs = baseDelayUs();
    }
}

void MotorDriverA4988::pulse() {
    if (!is_running) {
        return;    
    }

    // Create a complete STEP pulse on each timer tick.
    high();
    delayMicroseconds(5);
    low();
}
