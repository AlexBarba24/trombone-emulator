#include "stepper.h"

#define TIMER_FREQ 72000000UL
#define MAX_ACCEL 60
#define MIN_PERIOD 4500
#define MIN_SPEED 40000
#define ACCEL_STEPS ((MIN_SPEED - MIN_PERIOD + MAX_ACCEL - 1) / MAX_ACCEL)

int current_period = 17999;
int target_period = 4500;
int start_decel = 0;
int target_pos = 0;
int stepper_pos = 0;
int stepper_dir = 0;
bool stepper_enabled = false;

void update_stepper_period(uint32_t period) {
  XMC_CCU4_SLICE_SetTimerPeriodMatch(CCU40_CC40, period);
  XMC_CCU4_SLICE_SetTimerCompareMatch(CCU40_CC40, period / 2);
  XMC_CCU4_EnableShadowTransfer(CCU40, XMC_CCU4_SHADOW_TRANSFER_SLICE_0);
}

void update_stepper_dir(int dir) {
  if (dir >= 1) {
    XMC_GPIO_SetOutputLevel(STEPPER_DIR_PORT, STEPPER_DIR_PIN,
                            XMC_GPIO_OUTPUT_LEVEL_LOW);
    stepper_dir = 1;
  } else {
    XMC_GPIO_SetOutputLevel(STEPPER_DIR_PORT, STEPPER_DIR_PIN,
                            XMC_GPIO_OUTPUT_LEVEL_HIGH);
    stepper_dir = -1;
  }
}

void enable_stepper() {
  XMC_GPIO_SetOutputLevel(STEPPER_EN_PORT, STEPPER_EN_PIN,
                          XMC_GPIO_OUTPUT_LEVEL_LOW);
  stepper_enabled = true;
}

void disable_stepper() {
  XMC_GPIO_SetOutputLevel(STEPPER_EN_PORT, STEPPER_EN_PIN,
                          XMC_GPIO_OUTPUT_LEVEL_HIGH);
  stepper_enabled = false;
}

void stepper_move(int target) {
  if (stepper_pos - 5 <= target && stepper_pos + 5 >= target)
    return;
  int steps = target - stepper_pos;
  if ((steps > 0 ? steps : -steps) < ACCEL_STEPS)
    start_decel = stepper_pos + (steps / 2);
  else
    start_decel = stepper_dir * ACCEL_STEPS + target;
  // start_decel = stepper_pos + (steps / 2);
  target_pos = target;
  current_period = MIN_SPEED;
  target_period = MIN_PERIOD;
  update_stepper_dir(target > stepper_pos);
  enable_stepper();
}

void CCU40_0_IRQHandler() {
  if (stepper_enabled) {
    stepper_pos += stepper_dir;
  }
  if (stepper_pos - 5 <= target_pos && stepper_pos + 5 >= target_pos) {
    if (stepper_enabled) {
      disable_stepper();
    }
    return;
  }
  if (stepper_dir == 1 && stepper_pos >= start_decel) {
    target_period = MIN_SPEED;
  } else if (stepper_dir == 0 && stepper_pos <= start_decel) {
    target_period = MIN_SPEED;
  }
  if (current_period - 50 < target_period &&
      current_period + 50 > target_period) {
    return;
  } else if (current_period < target_period) {
    current_period += MAX_ACCEL;
  } else {
    current_period -= MAX_ACCEL;
  }
  if (current_period < MIN_PERIOD) {
    current_period = MIN_PERIOD;
  }
  update_stepper_period(current_period);
}
