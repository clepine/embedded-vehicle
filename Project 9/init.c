#include "Include/macros.h"
#include "Include/interrupts.h"
#include <msp430.h>

extern char display_line[4][11];
extern char *display[4];
extern volatile unsigned char update_display;
void Init_Conditions(void){
//------------------------------------------------------------------------------

  unsigned int i;
  for(i=0;i<11;i++){
    display_line[0][i] = RESET_STATE;
    display_line[1][i] = RESET_STATE;
    display_line[2][i] = RESET_STATE;
    display_line[3][i] = RESET_STATE;
  }
  display_line[0][10] = 0;
  display_line[1][10] = 0;
  display_line[2][10] = 0;
  display_line[3][10] = 0;

  display[0] = &display_line[0][0];
  display[1] = &display_line[1][0];
  display[2] = &display_line[2][0];
  display[3] = &display_line[3][0];
  update_display = 0;


// Interrupts are disabled by default, enable them.
  enable_interrupts();
//------------------------------------------------------------------------------
}

void Init_ADC(void){
//------------------------------------------------------------------------------
// V_DETECT_L (0x04) // Pin 2 A2
// V_DETECT_R (0x08) // Pin 3 A3
// V_THUMB (0x20) // Pin 5 A5
//------------------------------------------------------------------------------

// --- ADCCTL0 ---
  ADCCTL0 = 0;
  ADCCTL0 |= ADCSHT_2;    // 16 ADC clocks sample time
  ADCCTL0 |= ADCMSC;      // multiple sample/convert
  ADCCTL0 |= ADCON;       // ADC on

// --- ADCCTL1 ---
  ADCCTL1 = 0;
  ADCCTL1 |= ADCSHS_0;    // trigger from ADCSC bit
  ADCCTL1 |= ADCSHP;      // sampling timer
  ADCCTL1 &= ~ADCISSH;
  ADCCTL1 |= ADCDIV_0;    // /1
  ADCCTL1 |= ADCSSEL_0;   // MODCLK
  ADCCTL1 |= ADCCONSEQ_0; // single-channel, single-conversion

// --- ADCCTL2 ---
  ADCCTL2 = 0;
  ADCCTL2 |= ADCPDIV0;    // pre-div /1
  ADCCTL2 |= ADCRES_2;    // 12-bit
  ADCCTL2 &= ~ADCDF;      // unsigned
  ADCCTL2 &= ~ADCSR;      // up to 200 ksps

// --- MCTL0: start at A2 (Left) per “This needs to be the initial channel” ---
  ADCMCTL0 = 0;
  ADCMCTL0 |= ADCSREF_0;  // AVCC/AVSS
  ADCMCTL0 |= ADCINCH_2;  // start at A2 (Left)
  ADC_Channel = 0;

  ADCIE |= ADCIE0;        // interrupt on conversion complete
  ADCCTL0 |= ADCENC;      // enable conversion
  ADCCTL0 |= ADCSC;       // start first sample
}

