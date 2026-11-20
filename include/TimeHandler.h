#ifndef TIMEHANDLER_H
#define TIMEHANDLER_H

// Tracks how many milliseconds has passed since program initialization, 
// provides functions for getting timestamps and calculating timestamp 
// intervals.

// The Timer Handler uses an XMC timer with an interrupt every ms to count 
// elapsed ms since initialization. It uses the 

#include <stdint.h>

/**
 * @brief Initializes the TimerHandler, which begins tracking the number of 
 * milliseconds that have passed after this point.
 * 
 * @return `int` 0 if successful, otherwise error.
 */
int TimeHandler_init(void);

/**
 * @brief Captures a timestamp. This value represents the number of milliseconds
 * having passed since init.
 * 
 * @return `uint32_t` Timestamp. 
 */
uint32_t TimeHandler_get_timestamp(void);

/**
 * @brief Given two timestamps, calculates the interval in milliseconds 
 * between them.
 *
 * `end` MUST be greater than or equal to `start`.
 * 
 * @param start Start timestamp.
 * @param end Ending timestamp.
 *
 * @return `uint32_t` Elapsed interval in milliseconds between timestamps. 
 */
uint32_t TimeHandler_calc_interval(uint32_t start, uint32_t end);

#endif
