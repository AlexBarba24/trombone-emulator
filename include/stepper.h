#include "NoteDef.h"
#include "XMC4700.h"
#include "cy_utils.h"
#include "cybsp.h"
#include "xmc4_gpio.h"
#include "xmc_ccu4.h"
#include "xmc_common.h"
#include "xmc_gpio.h"

#define STEPPER_MAX_SPEED 100
#define STEPPER_ACCEL 10
#define STEPPER_EN_PORT XMC_GPIO_PORT0
#define STEPPER_EN_PIN 12
#define STEPPER_DIR_PORT XMC_GPIO_PORT0
#define STEPPER_DIR_PIN 14
#define STEPPER_STEP_PORT XMC_GPIO_PORT0
#define STEPPER_STEP_PIN 15

void update_stepper_period(uint32_t period);

void update_stepper_dir(int dir);

void enable_stepper();

void disable_stepper();

void stepper_move(int target);

void stepper_move_note(Note note);