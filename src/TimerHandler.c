// Tracks how many milliseconds has passed since program initialization, 
// provides functions for getting timestamps and calculating timestamp 
// intervals.

#include <stdint.h>
#include <stdlib.h>

#include "xmc_ccu4.h"


#include "TimeHandler.h"

// Number of milliseconds that have passed since the TimerHandler was
// initialized.
static volatile uint32_t ms_since_init;


// ISR for when the timer reaches its period register, every ms. Simply 
// increment the number of milliseconds that have elapsed.
void CCU40_1_IRQHandler(void)
{
    XMC_CCU4_SLICE_ClearEvent(
        CCU40_CC41,
        XMC_CCU4_SLICE_IRQ_ID_PERIOD_MATCH
    );

    ++ms_since_init;
}

int TimeHandler_init()
{
    // Enable the service request for period match.
    NVIC_ClearPendingIRQ(CCU40_1_IRQn);
    NVIC_EnableIRQ(CCU40_1_IRQn);

    return 0;
}

uint32_t TimeHandler_get_timestamp() { return ms_since_init; }

uint32_t TimeHandler_calc_interval(uint32_t start, uint32_t end)
{
    return end - start;
}
