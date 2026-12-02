#include "stepper.h"
#include "NoteDef.h"
#include "XMC4700.h"

// Using David Austin's Stepper-motor profile
// https://karpova-lab.github.io/syringe-pump/latest/homepage/Stepper_Motor_Speed_Profile.pdf

#define SLIDE_RANGE 7400

#define TIMER_FREQ 72000000UL

#define ACCEL_STEPS ((MIN_SPEED - MIN_PERIOD + MAX_ACCEL - 1) / MAX_ACCEL)

// #define STEP_ACCEL 17800
#define STEP_ACCEL 400000
// #define STEP_ACCEL 178000
#define MIN_PERIOD 2250
#define MAX_PERIOD 40000

#define FIRST_POS 0
#define SECOND_POS (0.2 * SLIDE_RANGE)
#define THIRD_POS (0.4 * SLIDE_RANGE)
#define FOURTH_POS (0.6 * SLIDE_RANGE)
#define FIFTH_POS (0.8 * SLIDE_RANGE)
#define SIXTH_POS (0.95 * SLIDE_RANGE)
#define SEVENTH_POS (SLIDE_RANGE)

#define W_FAST (TIMER_FREQ / MIN_PERIOD)
#define W_SLOW (TIMER_FREQ / MAX_PERIOD)

// Calculated with (w^2)/(2a(w'))
// angle treated as 1 since measured in steps/s
#define SLOW_N (W_SLOW * W_SLOW) / (2 * STEP_ACCEL)
#define FAST_N (W_FAST * W_FAST) / (2 * STEP_ACCEL)

int current_period = 17999;
int target_period = 4500;
int last_period;
int start_decel = 0;
int target_pos = 0;
int stepper_pos = 0;
int stepper_dir = 0;
bool stepper_enabled = false;
volatile bool stepper_moving = false;
int accel_n;
int fastest_prd = 40000;

void update_stepper_period(uint32_t period) {
  if (period == 0) {
    XMC_CCU4_SLICE_StopTimer(ccu4_0_ch_0_HW);
    XMC_CCU4_SLICE_ClearTimer(ccu4_0_ch_0_HW);
    stepper_moving = false;
  } else {
    XMC_CCU4_SLICE_SetTimerPeriodMatch(CCU40_CC40, period);
    XMC_CCU4_SLICE_SetTimerCompareMatch(CCU40_CC40, period / 2);
    XMC_CCU4_EnableShadowTransfer(CCU40, XMC_CCU4_SHADOW_TRANSFER_SLICE_0);
  }
}

void update_stepper_dir(int dir) {
  if (dir >= 1) {
    XMC_GPIO_SetOutputLevel(STEPPER_DIR_PORT, STEPPER_DIR_PIN,
                            XMC_GPIO_OUTPUT_LEVEL_HIGH);
    stepper_dir = 1;
  } else {
    XMC_GPIO_SetOutputLevel(STEPPER_DIR_PORT, STEPPER_DIR_PIN,
                            XMC_GPIO_OUTPUT_LEVEL_LOW);
    stepper_dir = -1;
  }
}

void enable_stepper() {
  XMC_GPIO_SetOutputLevel(STEPPER_EN_PORT, STEPPER_EN_PIN,
                          XMC_GPIO_OUTPUT_LEVEL_LOW);
  stepper_enabled = true;
  XMC_CCU4_SLICE_StartTimer(ccu4_0_ch_0_HW);
}

void disable_stepper() {
  XMC_GPIO_SetOutputLevel(STEPPER_EN_PORT, STEPPER_EN_PIN,
                          XMC_GPIO_OUTPUT_LEVEL_HIGH);
  stepper_enabled = false;
}

void stepper_move_note(Note note) {
  switch (note) {
  case NOTE_BFLAT_2:
  case NOTE_FNAT_3:
  case NOTE_BFLAT_3:
  case NOTE_DNAT_4:
  case NOTE_FNAT_4:
    stepper_move((int)FIRST_POS);
    break;
  case NOTE_ANAT_2:
  case NOTE_ENAT_3:
  case NOTE_ANAT_3:
  case NOTE_DFLAT_4:
  case NOTE_ENAT_4:
    stepper_move((int)SECOND_POS);
    break;
  case NOTE_AFLAT_2:
  case NOTE_EFLAT_3:
  case NOTE_AFLAT_3:
  case NOTE_CNAT_4:
  case NOTE_EFLAT_4:
    stepper_move((int)THIRD_POS);
    break;
  case NOTE_GNAT_2:
  case NOTE_DNAT_3:
  case NOTE_GNAT_3:
  case NOTE_BNAT_3:
    stepper_move((int)FOURTH_POS);
    break;
  case NOTE_GFLAT_2:
  case NOTE_DFLAT_3:
  case NOTE_GFLAT_3:
    stepper_move((int)FIFTH_POS);
    break;
  case NOTE_FNAT_2:
  case NOTE_CNAT_3:
    stepper_move((int)SIXTH_POS);
    break;
  case NOTE_BNAT_2:
    stepper_move((int)SEVENTH_POS);
    break;
  case NOTE_NONE:
    break;
  }
}

void stepper_move(int target) {
  // Disable interrupts while queuing commands to prevent
  // concurrency issues
  NVIC_DisableIRQ(CCU40_2_IRQn);
  target_pos = target;

  if (!stepper_moving && target != stepper_pos) {
    if (!stepper_enabled)
      enable_stepper();

    update_stepper_dir(target > stepper_pos ? 1 : -1);

    accel_n = SLOW_N;
    current_period = MAX_PERIOD;

    /* Timer is stopped, so the shadow transfer applies immediately:
       the very first step uses the slow start period. */
    XMC_CCU4_SLICE_StopTimer(ccu4_0_ch_0_HW);
    XMC_CCU4_SLICE_ClearTimer(ccu4_0_ch_0_HW);
    update_stepper_period(MAX_PERIOD);

    stepper_moving = true;
    XMC_CCU4_SLICE_StartTimer(ccu4_0_ch_0_HW);
  }

  NVIC_EnableIRQ(CCU40_2_IRQn);
}

void CCU40_2_IRQHandler() {
  if (!stepper_moving)
    return;
  stepper_pos += stepper_dir;
  if (current_period < fastest_prd)
    fastest_prd = current_period;

  int remaining = (target_pos - stepper_pos) * stepper_dir;
  // Steo number to start decelerating
  int stop_distance = accel_n - SLOW_N;

  if (remaining == 0 && stop_distance == 0) {
    update_stepper_period(0);
    return;
  }

  if (remaining > (int32_t)stop_distance) {
    // Accelerate
    if (accel_n < FAST_N) {
      accel_n++;
      current_period -= (2 * current_period) / (4 * accel_n + 1);
      if (current_period < MIN_PERIOD)
        current_period = MIN_PERIOD;
    }
  } else if (stop_distance > 0) {
    // Braking
    current_period += (2 * current_period) / (4 * accel_n - 1);
    accel_n--;
    if (current_period > MAX_PERIOD)
      current_period = MAX_PERIOD;
  } else {
    // Reverse if past target
    update_stepper_dir(-stepper_dir);
  }

  update_stepper_period(current_period);
}
