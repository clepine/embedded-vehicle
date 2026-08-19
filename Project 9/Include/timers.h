#ifndef TIMERS_H_
#define TIMERS_H_

#include <msp430.h>

// ---------- TB0 (timing + LCD gate) ----------
extern volatile unsigned int  Time_Sequence;   // +1 every 10 ms (CCR0)
extern volatile unsigned char update_display;  // set TRUE every 200 ms

void Init_Timer_B0(void);
void Init_Timers();

// ---------- TB3 (LCD backlight) ----------
#define PWM_PERIOD             (TB3CCR0)
#define LCD_BACKLITE_DIMING    (TB3CCR5)   // TB3.5 -> P6.4


void Init_Timer_B3(void);

#endif // TIMERS_H_
