#include "Include/timers.h"
#include <string.h>
#include "Include/functions.h"
#include "Include/LCD.h"
#include "Include/macros.h"
#include "Include/ports.h"
#include "Include/interrupts.h"

volatile unsigned int  Time_Sequence = 0;   // increments from a timer or main loop
volatile char one_time      = 0;   // flag used by LED/display logic
unsigned int currentTime = 0;

extern volatile unsigned int Time_Sequence;   // already defined & incremented
static volatile unsigned int deadline_ticks = 0;

void start_ms_timer(unsigned int ms){
  // Convert ms to 10 ms ticks (round up)
  unsigned int ticks = (ms + 9) / 10;
  deadline_ticks = Time_Sequence + ticks;
}

// Wrap-safe “is deadline reached?” check
unsigned char timer_done(void){
  // Signed difference handles 16-bit wrap-around
  return ( (short)(Time_Sequence - deadline_ticks) ) >= 0;
}


void Init_Timers(void) {
	Init_Timer_B0();
	//Init_Timer_B1();
	//Init_Timer_B2();
	Init_Timer_B3();
};

// Timer B0 initialization sets up both B0_0, B0_1-B0_2 and overflow
void Init_Timer_B0(void) {
TB0CTL = TBSSEL__SMCLK; // SMCLK source

TB0CTL |= ID__2; // Divide clock by 2
TB0EX0 = TBIDEX__8; // Divide clock by an additional 8

TB0CCR0 = TB0CCR0_INTERVAL; // CCR0 = 10ms
TB0CCTL0 = CCIE; // CCR0 enable interrupt

TB0CTL |= TBCLR; // Resets TB0R, clock divider, count direction
TB0CTL |= MC__CONTINUOUS; // Continuous up

// TB0CCR1 = TB0CCR1_INTERVAL; // CCR1
// TB0CCTL1 |= CCIE; // CCR1 enable interrupt
// TB0CCR2 = TB0CCR2_INTERVAL; // CCR2
// TB0CCTL2 |= CCIE; // CCR2 enable interrupt

TB0CTL &= ~TBIE;
TB0CTL &= ~TBIFG; // Disable Overflow Interrupt
// Clear Overflow Interrupt flag
}

void Init_Timer_B3(void) {
//------------------------------------------------------------------------------
// SMCLK source, up count mode, PWM Right Side
// TB3.1 P6.0 L_FORWARD
// TB3.2 P6.1 R_FORWARD
// TB3.3 P6.2 L_REVERSE
// TB3.4 P6.3 R_REVERSE
// TB3.5 P6.4 LCD_BACKLITE
//------------------------------------------------------------------------------
	TB3CTL = TBSSEL__SMCLK; // SMCLK
	TB3CTL |= MC__UP; // Up Mode
	TB3CTL |= TBCLR; // Clear TAR

	PWM_PERIOD = WHEEL_PERIOD;		 // PWM Period

	TB3CCTL1 = OUTMOD_7;             // CCR1 reset/set
	LEFT_FORWARD_SPEED = WHEEL_OFF;  // P6.0 Left Forward PWM duty cycle

	TB3CCTL2 = OUTMOD_7;             // CCR2 reset/set
	RIGHT_FORWARD_SPEED = WHEEL_OFF; // P6.1 Right Forward PWM duty cycle

	TB3CCTL3 = OUTMOD_7; 			 // CCR3 reset/set
	LEFT_REVERSE_SPEED = WHEEL_OFF;  // P6.2 Left Reverse PWM duty cycle

	TB3CCTL4 = OUTMOD_7; 			 // CCR4 reset/set
	RIGHT_REVERSE_SPEED = WHEEL_OFF; // P6.3 Right Reverse PWM duty cycle

	TB3CCTL5 = OUTMOD_7;  			  // CCR5 reset/set
	LCD_BACKLITE_DIMING = PERCENT_80; // P6.4 LCD_BACKLITE On Diming percent


//------------------------------------------------------------------------------
}

