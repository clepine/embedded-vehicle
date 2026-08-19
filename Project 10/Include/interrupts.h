
#ifndef INTERRUPTS_H_
#define INTERRUPTS_H_

#include <msp430.h>

extern volatile unsigned char sw1_pressed;
extern volatile unsigned char sw2_pressed;

extern volatile unsigned char sw1_debouncing;
extern volatile unsigned char sw2_debouncing;

extern volatile unsigned int  sw1_db_count;
extern volatile unsigned int  sw2_db_count;

extern volatile unsigned int timeV;

extern volatile unsigned int ADC_Thumb;
extern volatile unsigned int ADC_Left_Detect;
extern volatile unsigned int ADC_Right_Detect;
extern volatile unsigned char ADC_Channel;  // 0,1,2 index


// Call once at startup to configure the ports and enable the port interrupts.
void Init_Switch_Interrupts(void);


#endif
