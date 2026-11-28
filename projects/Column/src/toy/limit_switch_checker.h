#ifndef LIMIT_SWITCH_CHECKER_H
#define LIMIT_SWITCH_CHECKER_H

#include <Arduino.h>
#include "../../lib/system/timer/timer_handler.h"
#include "../../lib/system/timer/timer_control.h"
#include "../../lib/logic/limit_switch/limit_switch.h"
#include "../../lib/motors/stepper_motor/stepper_motor_driver.h"

class LimitSwitchChecker : public TimerHandler {
public:
  LimitSwitchChecker(LimitSwitch& limitSwitch1, LimitSwitch& limitSwitch2, StepperMotorDriver& motor, TimerControl& timerControl, unsigned long intervalMs = 50)
    : TimerHandler(intervalMs), timerControl(timerControl),
      limitSwitch1(limitSwitch1), limitSwitch2(limitSwitch2), motor(motor) {}

  void setup() {
    timerControl.add_millisecond_handler(this);
  }

  void handleTimerEvent() override {
    limitSwitch1.checkTriggered();
    limitSwitch2.checkTriggered();

    // Stop immediately when running into a triggered limit instead of waiting
    // for the next radio command (which can be up to RESEND_INTERVAL_MS old).
    if (!motor.isRunning()) {
      return;
    }
    if (limitSwitch1.isTriggered() && motor.getDirection() == DOWN) {
      motor.setIsRunning(false);
    } else if (limitSwitch2.isTriggered() && motor.getDirection() == UP) {
      motor.setIsRunning(false);
    }
  }

private:
  TimerControl& timerControl;
  LimitSwitch& limitSwitch1;
  LimitSwitch& limitSwitch2;
  StepperMotorDriver& motor;
};

#endif
