#include <Arduino.h>

#include "../../lib/system/timer/timer_control.h"
#include "../../lib/communication/radio_transmitter/rf24_radio_transmitter_manager.h"
#include "../../lib/motors/stepper_motor/motor_driver_a4988.h"
#include "../../lib/motors/stepper_motor/stepper_motor_radio_controller.h"
#include "../../lib/motors/stepper_motor/stepper_motor_timer_adapter.h"
#include "../../lib/logic/limit_switch/limit_switch.h"
#include "limit_switch_checker.h"

// Motor 1 pins (X axis)
constexpr uint8_t MOTOR_Y_STEP_PIN = 3;
constexpr uint8_t MOTOR_Y_DIR_PIN = 2;

// Motor 2 pins (Y axis)

constexpr uint8_t MOTOR_X_STEP_PIN = 4;
constexpr uint8_t MOTOR_X_DIR_PIN = 5;

// Step delay multiplier for X axis. Kept at 1.0 (same speed range as Y): at 4.0
// X ran only ~69 full steps/s at stage 1, inside the low-speed resonance band,
// which made it turn very loudly. Y at 1.0 (~278+ full steps/s) runs smooth.
// To make X slower than Y, send a lower X stage in the Move command instead of
// slowing the pulses below this range.
constexpr float MOTOR_X_DELAY_MULTIPLIER = 1.0f;

// Limit switch pins for X-axis
// Wire one side of switch to these pins, other side to GND
// Uses INPUT_PULLUP, so switch to GND = LOW = trigg  ered
constexpr uint8_t X_LIMIT_MIN_PIN = 6;  // Backward/negative limit (LEFT)
constexpr uint8_t X_LIMIT_MAX_PIN = 7;  // Forward/positive limit (RIGHT)

// Radio pins
constexpr uint8_t RADIO_CE_PIN = 9;
constexpr uint8_t RADIO_CSN_PIN = 8;
constexpr bool IS_DEBUG = true;

// Global objects
TimerControl timerControl;
MotorDriverA4988 motorX(MOTOR_X_STEP_PIN, MOTOR_X_DIR_PIN, MOTOR_X_DELAY_MULTIPLIER);
MotorDriverA4988 motorY(MOTOR_Y_STEP_PIN, MOTOR_Y_DIR_PIN);
StepperMotorTimerAdapter motorXAdapter(motorX);
StepperMotorTimerAdapter motorYAdapter(motorY);

// Limit switches for X-axis
LimitSwitch xLimitMin(X_LIMIT_MIN_PIN);
LimitSwitch xLimitMax(X_LIMIT_MAX_PIN);
LimitSwitchChecker limitSwitchChecker(xLimitMin, xLimitMax, motorY, timerControl);

// Radio transmitter (receiver) setup
const byte radioAddress[5] = {0x30, 0x30, 0x30, 0x30, 0x31};
RF24RadioTransmitterManager radioTransmitter(RADIO_CE_PIN, RADIO_CSN_PIN, radioAddress, timerControl);

StepperMotorRadioController stepperMotorRadioControllerX(motorX, CONTROL_X, nullptr, nullptr, IS_DEBUG);
StepperMotorRadioController stepperMotorRadioControllerY(motorY, CONTROL_Y, &xLimitMin, &xLimitMax, IS_DEBUG);

void setupRadioControl() {
  radioTransmitter.setup(true);
  radioTransmitter.addCommandHandler(&stepperMotorRadioControllerX);
  radioTransmitter.addCommandHandler(&stepperMotorRadioControllerY);
  if (radioTransmitter.getRadioTransmitter().isReady()) {
    Serial.println("Radio control initialized");
  } else {
    Serial.println("Radio control unavailable: RF24 initialization failed");
  }
}

void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println("Column - Motor Control with Limit Switches");

  // Setup limit switches
  xLimitMin.setup();
  xLimitMax.setup();
  limitSwitchChecker.setup();
  
  motorX.setIsRunning(false);
  motorY.setIsRunning(false);
  timerControl.add_microsecond_handler(&motorXAdapter);
  timerControl.add_microsecond_handler(&motorYAdapter);

  setupRadioControl();
}

void loop() {
  // Process radio messages via timer
  timerControl.loop();
}
