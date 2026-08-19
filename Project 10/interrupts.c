#include <string.h>

#include "msp430.h"
#include "Include/interrupts.h"
#include "Include/ports.h"
#include "Include/timers.h"
#include "Include/macros.h"
#include "Include/LCD.h"

extern char display_line[4][11];   // 4 lines, 10 chars + '\0'
extern volatile unsigned char display_changed;
extern volatile unsigned char update_display; // you set this in the 200 ms gate

volatile unsigned char sw1_pressed_flag    = 0;
volatile unsigned char sw2_pressed_flag    = 0;

volatile unsigned char sw1_pressed = 0;
volatile unsigned char sw2_pressed = 0;

volatile unsigned char sw1_debouncing = 0;
volatile unsigned char sw2_debouncing = 0;

volatile unsigned int  sw1_db_count   = 0; //10ms count
volatile unsigned int  sw2_db_count   = 0;

volatile unsigned int  timeV          = 0;

volatile unsigned int  ADC_Thumb = 0;
volatile unsigned int  ADC_Left_Detect = 0;
volatile unsigned int  ADC_Right_Detect = 0;
volatile unsigned char ADC_Channel = 0;   // start at channel A2

volatile unsigned int g_10ms_downcounter;

// prototypes for serial TX helpers (defined in serial.c)
const char* _usb_tx_next(void);
void _usb_tx_advance(void);
void _usb_tx_done(void);


void Init_Switch_Interrupts(void){

}

#pragma vector = TIMER0_B0_VECTOR
__interrupt void timer(void) {
	static unsigned int tick_200 = 0;	//count 10ms ticks to 200ms
	static unsigned int blink_200 = 0;	//backlight blink

	//10 ms heartbeat
	Time_Sequence++;
	tick_200++;
	blink_200++;

	//safe LCD update
	if (tick_200 >= TICKS_PER_200MS) {	//20 * 10 = 200ms
		tick_200 = 0;
		update_display = 1;		//Display_Process() does the work
	}

	if (g_10ms_downcounter) {
	  g_10ms_downcounter--;
	}

	TB0CCR0 += TB0CCR0_INTERVAL; //10ms base tick

}

//one shot devounce timer
#pragma vector = TIMER0_B1_VECTOR
__interrupt void TIMER0_B1_ISR(void){
//----------------------------------------------------------------------------
// TimerB0 1-2, Overflow Interrupt Vector (TBIV) handler
//----------------------------------------------------------------------------
	switch(__even_in_range(TB0IV,14)){
	case 0: break; // No interrupt
	case 2: // CCR1 not used
		if (sw1_debouncing) {
		      // count another 10 ms
		      if (++sw1_db_count >= DEBOUNCE_TICKS) {
		        // debounce complete: stop CCR1, clear flags, re-enable SW1. :contentReference[oaicite:6]{index=6}
		        TB0CCTL1 &= ~(CCIE | CCIFG);
		        P4IFG    &= ~SW1;
		        P4IE     |=  SW1;
		        sw1_debouncing = 0;
		        sw1_db_count   = 0;
		      } else {
		        // schedule next 10 ms tick (continuous mode add) :contentReference[oaicite:7]{index=7}
		        TB0CCR1 += TB0CCR0_INTERVAL; //same 10 ms base
		        TB0CCTL1 &= ~CCIFG;
		      }
		    } else {
		      // not debouncing: make sure CCR1 stays idle
		      TB0CCTL1 &= ~(CCIE | CCIFG);
		    }

		break;
	case 4: // CCR2 not used
		if (sw2_debouncing) {
		      if (++sw2_db_count >= DEBOUNCE_TICKS) {
		        TB0CCTL2 &= ~(CCIE | CCIFG);
		        P2IFG    &= ~SW2;
		        P2IE     |=  SW2;
		        sw2_debouncing = 0;
		        sw2_db_count   = 0;
		      } else {
		        TB0CCR2 += TB0CCR0_INTERVAL;  // every 10 ms
		        TB0CCTL2 &= ~CCIFG;
		      }
		    } else {
		      TB0CCTL2 &= ~(CCIE | CCIFG);
		    }
		break;
	case 14: // overflow

		break;
	default:
		break;
  }
}

#pragma vector=PORT4_VECTOR
__interrupt void Port4_ISR(void){
	sw1_pressed = 1;
	sw1_pressed_flag = 1;
  if (P4IFG & SW1) {
    P4IE   &= ~SW1;               // 1) disable SW1
    P4IFG  &= ~SW1;               // 2) clear SW1 flag
    TB0CCTL1 &= ~CCIFG;           // 3) clear TB0 CCR1 flag

    TB0CCR1  = TB0R + TB0CCR0_INTERVAL; // 4) first 10 ms “tick”
    TB0CCTL1 |= CCIE;              // 5) enable CCR1

    sw1_debouncing = 1;
    sw1_db_count   = 0;

    //strcpy(display_line[3], " Switch 1 ");
    //display_changed = 1;
  }
}

#pragma vector = PORT2_VECTOR
__interrupt void Port2_ISR(void){
	sw2_pressed = 1;
	sw2_pressed_flag = 1;
	if (P2IFG & SW2) {
		P2IE   &= ~SW2;               // 1) disable SW2
		P2IFG  &= ~SW2;               // 2) clear SW2 flag
		TB0CCTL2 &= ~CCIFG;           // 3) clear TB0 CCR2 flag

		TB0CCR2  = TB0R + TB0CCR0_INTERVAL; // 4) first 10 ms “tick”
		TB0CCTL2 |= CCIE;              // 5) enable CCR2

		sw2_debouncing = 1;
		sw2_db_count   = 0;

	    //strcpy(display_line[3], " Switch 2 ");
	    //display_changed = 1;
	}
}

#pragma vector = ADC_VECTOR
__interrupt void ADC_ISR(void){
  switch(__even_in_range(ADCIV, ADCIV_ADCIFG)){
    case ADCIV_NONE:        break;
    case ADCIV_ADCIFG: {
      ADCCTL0 &= ~ADCENC;   // stop ENC to change channel safely
      switch (ADC_Channel++){
        case 0x00: // A2 -> A3
          ADC_Left_Detect = ADCMEM0;
          ADCMCTL0 &= ~ADCINCH_2;
          ADCMCTL0 |=  ADCINCH_3;
          break;
        case 0x01: // A3 -> A5
          ADC_Right_Detect = ADCMEM0;
          ADCMCTL0 &= ~ADCINCH_3;
          ADCMCTL0 |=  ADCINCH_5;
          break;
        case 0x02: // A5 -> A2 (wrap)
          ADC_Thumb = ADCMEM0;
          ADCMCTL0 &= ~ADCINCH_5;
          ADCMCTL0 |=  ADCINCH_2;
          ADC_Channel = 0;
          break;
        default: break;
      }
      ADCCTL0 |= ADCENC;    // re-enable
      ADCCTL0 |= ADCSC;     // start next sample
    } break;
    default: break;
  }
}


unsigned char detect_black(void){
  unsigned int thr = ADC_Thumb;
  unsigned int margin = (thr / 20) + 20; // ~5% + small floor
  // For these boards, black usually gives LOWER voltage.
  unsigned char hit = (ADC_Left_Detect  > (thr + margin)) ||
                      (ADC_Right_Detect > (thr + margin));
  static unsigned char cnt = 0;          // require persistence
  if (hit) { if (cnt < 4) cnt++; } else { if (cnt) cnt--; }
  return (cnt >= 3);                      // ≈30–40 ms of confirmation
}






