#include  "msp430.h"
#include  <string.h>
#include  "Include/functions.h"
#include  "Include/LCD.h"
#include  "Include/macros.h"
#include  "Include/ports.h"
#include  "Include/wheels.h"
#include  "Include/Switches.h"


char sw1_position = RELEASED;
char sw2_position = RELEASED;

char okay_to_look_at_switch1 = OKAY;
char okay_to_look_at_switch2 = OKAY;

unsigned int  count_debounce_SW1 = DEBOUNCE_RESTART;
unsigned int  count_debounce_SW2 = DEBOUNCE_RESTART;

static volatile unsigned int  sw1_down_ts = 0;  // Time_Sequence when SW1 pressed
static volatile unsigned int  sw2_down_ts = 0;  // Time_Sequence when SW2 pressed


//------------------------------------------------------------------------------
void Switches_Process(void){
//------------------------------------------------------------------------------
// This function calls the individual Switch Functions
//------------------------------------------------------------------------------
Switch1_Process();
Switch2_Process();
}


//------------------------------------------------------------------------------
void Switch1_Process(void){
//------------------------------------------------------------------------------
// Switch 1 Configurations
// Port P4 Pin 1
//------------------------------------------------------------------------------
if (okay_to_look_at_switch1 && sw1_position){
	if (!(P4IN & SW1)){
		sw1_position = PRESSED;
		okay_to_look_at_switch1 = NOT_OKAY;
		count_debounce_SW1 = DEBOUNCE_RESTART;
	}
}
	if (count_debounce_SW1 <= DEBOUNCE_TIME){
		count_debounce_SW1++;
	}else{
		okay_to_look_at_switch1 = OKAY;
		if (P4IN & SW1){
			sw1_position = RELEASED;
		}
	}
}
//------------------------------------------------------------------------------


//------------------------------------------------------------------------------
void Switch2_Process(void){
//------------------------------------------------------------------------------
// Switch 2 Configurations
// Port P2 Pin 3
//------------------------------------------------------------------------------
if (okay_to_look_at_switch2 && sw2_position){
	if (!(P2IN & SW2)){
		sw2_position = PRESSED;
		okay_to_look_at_switch2 = NOT_OKAY;
		count_debounce_SW2 = DEBOUNCE_RESTART;

	}
}
	if (count_debounce_SW2 <= DEBOUNCE_TIME){
		count_debounce_SW2++;
	}else{
		okay_to_look_at_switch2 = OKAY;
		if (P2IN & SW2){
			sw2_position = RELEASED;
		}
	}
}
//------------------------------------------------------------------------------
