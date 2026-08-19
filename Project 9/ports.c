/**
 * CHARLES LEPINE
 * SEPTEMBER 15TH
 */
#include "msp430.h"
#include "Include/macros.h"
#include "Include/ports.h"
#include "Include/functions.h"


void Init_Ports(void) {

	Init_Port1();
	Init_Port2();
	Init_Port3();
	Init_Port4();
	Init_Port5();
	Init_Port6();

	}

void Init_Port1(void) {

	P1OUT = 0x00;
	P1DIR = 0x00;

	P1SEL0 &= ~RedLED; // GPIO operation
	P1SEL1 &= ~RedLED; // GPIO operation
	P1OUT &= ~RedLED;  // Initial Value = Low / Off
	P1DIR |= RedLED;   // Direction = output


	P1SEL0 &= ~A1_SEEED;
	P1SEL1 &= ~A1_SEEED;
	P1OUT &= ~A1_SEEED;
	P1DIR |= A1_SEEED;


	P1SEL0 |=  V_DETECT_L; // SLOW_CLK GPIO operation
	P1SEL1 |=  V_DETECT_L; // SLOW_CLK GPIO operation
	P1OUT  &= ~V_DETECT_L;
	P1DIR  &= ~V_DETECT_L;   // Direction = output
	P1REN  &= ~V_DETECT_L;	//no pulls

	P1SEL0 |= V_DETECT_R;
    P1SEL1 |= V_DETECT_R;
	P1OUT  &= ~V_DETECT_R;
	P1DIR  &= ~V_DETECT_R;
	P1REN  &= ~V_DETECT_R;


	P1SEL0 &= ~A4_SEEED;
	P1SEL1 &= ~A4_SEEED;
	P1OUT  &= ~A4_SEEED;
	P1DIR  |= A4_SEEED;


	P1SEL0 |= V_THUMB;
	P1SEL1 |= V_THUMB;
	P1OUT  &= ~V_THUMB;
    P1DIR  &= ~V_THUMB;
    P1REN  &= ~V_THUMB;


	P1SEL0 |= UCA0RXD; //
	P1SEL1 &= ~UCA0RXD; //
	P1OUT  &= ~UCA0RXD;  // Initial Value = Low / Off
	P1DIR  &= ~UCA0RXD;   // Direction = input


	P1SEL0 |=  UCA0TXD; // Select module function
	P1SEL1 &= ~UCA0TXD; // Primary module
	P1OUT  &= ~UCA0TXD;  // Initial Value = Low / Off
	P1DIR  |=  UCA0TXD;   // Direction = OUTPUT


	//P1SEL0 |= UCA0TXD; // ADC OPERATION
	//P1SEL1 &= ~UCA0TXD;
	}


void Init_Port2(void){ // Configure Port 2

	P2OUT = 0x00; // P2 set Low
	P2DIR = 0x00; // Set P2 direction to output


	P2SEL0 &= ~SLOW_CLK; // SLOW_CLK GPIO operation
	P2SEL1 &= ~SLOW_CLK; // SLOW_CLK GPIO operation
	P2OUT &= ~SLOW_CLK;  // Initial Value = Low / Off
	P2DIR |= SLOW_CLK;   // Direction = output


	P2SEL0 &= ~CHECK_BAT; // CHECK_BAT GPIO operation
	P2SEL1 &= ~CHECK_BAT; // CHECK_BAT GPIO operation
	P2OUT &= ~CHECK_BAT;  // Initial Value = Low / Off
	P2DIR |= CHECK_BAT;   // Direction = output


	P2SEL0 &= ~IR_LED;  // P2_2 GPIO operation
	P2SEL1 &= ~IR_LED;  // P2_2 GPIO operation
	P2OUT &= ~IR_LED;   // Initial Value = Low / Off
	P2DIR |= IR_LED;    // Direction = output


	P2SEL0 &= ~SW2;   // SW2 set as I/O
	P2SEL1 &= ~SW2;   // SW2 set as I/O
	P2DIR  &= ~SW2;   // SW2 Direction = input
	P2OUT  |=  SW2;   // Configure pull-up resistor SW2
	P2REN  |=  SW2;   // Enable pull-up resistor SW2
	P2IES  |=  SW2;   // Falling edge interrupt
	P2IFG  &= ~SW2;   // Clear interrupt flag
	P2IE   |=  SW2;   // Enable SW1 interrupt


	P2SEL0 &= ~IOT_RUN_RED; // IOT_RUN_CPU GPIO operation
	P2SEL1 &= ~IOT_RUN_RED; // IOT_RUN_CPU GPIO operation
	P2OUT &= ~IOT_RUN_RED; // Initial Value = Low / Off
	P2DIR |= IOT_RUN_RED; // Direction = output
	P2SEL0 &= ~DAC_ENB; // DAC_ENB GPIO operation


	P2SEL1 &= ~DAC_ENB; // DAC_ENB GPIO operation
	P2OUT |= DAC_ENB;   // Initial Value = High
	P2DIR |= DAC_ENB;   // Direction = output


	P2SEL0 &= ~LFXOUT; // LFXOUT Clock operation
	P2SEL1 |= LFXOUT;  // LFXOUT Clock operation


	P2SEL0 &= ~LFXIN;  // LFXIN Clock operation
	P2SEL1 |= LFXIN;   // LFXIN Clock operation

	}
void Init_Port3(void) {


	P3OUT = 0x00;
	P3DIR = 0x00;

	P3SEL0 &= ~TEST_PROBE; // GPIO operation
	P3SEL1 &= ~TEST_PROBE; // GPIO operation
	P3OUT  &= ~TEST_PROBE;  // Initial Value = Low / Off
	P3DIR  |=  TEST_PROBE;  // Direction = output


	P3SEL0 &= ~DAC_CNTL_2; // GPIO operation
	P3SEL1 &= ~DAC_CNTL_2; // GPIO operation
	P3OUT  &= ~DAC_CNTL_2;  // Initial Value = Low / Off
	P3DIR  &= ~DAC_CNTL_2;  // Direction = input


	P3SEL0 &= ~OA2N; // GPIO operation
	P3SEL1 &= ~OA2N; // GPIO operation
	P3OUT  &= ~OA2N;  // Initial Value = Low / Off
	P3DIR  &= ~OA2N;  // Direction = input


	P3SEL0 &= ~OA2P; // GPIO operation
	P3SEL1 &= ~OA2P; // GPIO operation
	P3OUT  &= ~OA2P;  // Initial Value = Low / Off
	P3DIR  &= ~OA2P;  // Direction = input


	P3SEL0 &= ~SMCLK; // GPIO operation
	P3SEL1 &= ~SMCLK; // GPIO operation
	P3OUT  &= ~SMCLK;  // Initial Value = Low / Off
	P3DIR  &= ~SMCLK;  // Direction = input


	P3SEL0 &= ~DAC_CNTL_3; // GPIO operation
	P3SEL1 &= ~DAC_CNTL_3; // GPIO operation
	P3OUT  &= ~DAC_CNTL_3;  // Initial Value = Low / Off
	P3DIR  &= ~DAC_CNTL_3;  // Direction = input


	P3SEL0 &= ~IOT_LINK_GRN; // GPIO operation
	P3SEL1 &= ~IOT_LINK_GRN; // GPIO operation
	P3OUT  &= ~IOT_LINK_GRN;  // Initial Value = Low / Off
	P3DIR  |=  IOT_LINK_GRN;  // Direction = output


	P3SEL0 &= ~IOT_EN;     // GPIO
	P3SEL1 &= ~IOT_EN;     // GPIO
	P3OUT  &= ~IOT_EN;     // default HIGH
	P3DIR  |=  IOT_EN;     // OUTPUT


	}

void Init_Port4(void){ // Configure PORT 4

	P4OUT = 0x00; // P4 set Low
	P4DIR = 0x00; // Set P4 direction to output


	P4SEL0 &= ~RESET_LCD; // RESET_LCD GPIO operation
	P4SEL1 &= ~RESET_LCD; // RESET_LCD GPIO operation
	P4OUT &= ~RESET_LCD;  // Initial Value = Low / Off
	P4DIR |= RESET_LCD;   // Direction = output


	P4SEL0 &= ~SW1;   // SW1 set as I/O
	P4SEL1 &= ~SW1;   // SW1 set as I/O
	P4DIR  &= ~SW1;   // SW1 Direction = input
	P4OUT  |=  SW1;   // Configure pull-up resistor SW1
	P4REN  |=  SW1;   // Enable pull-up resistor SW1
	P4IES  |=  SW1;   // Falling edge interrupt
	P4IFG  &= ~SW1;   // Clear interrupt flag
	P4IE   |=  SW1;   // Enable SW1 interrupt


	P4SEL0 |= UCA1TXD;  // USCI_A1 UART operation
	P4SEL1 &= ~UCA1TXD; // USCI_A1 UART operation


	P4SEL0 |= UCA1RXD;  // USCI_A1 UART operation
	P4SEL1 &= ~UCA1RXD; // USCI_A1 UART operation


	P4SEL0 &= ~UCB1_CS_LCD; // UCB1_CS_LCD GPIO operation
	P4SEL1 &= ~UCB1_CS_LCD; // UCB1_CS_LCD GPIO operation
	P4OUT |= UCB1_CS_LCD; // Set SPI_CS_LCD Off [High]
	P4DIR |= UCB1_CS_LCD; // Set SPI_CS_LCD direction to output


	P4SEL0 |= UCB1CLK;  // UCB1CLK SPI BUS operation
	P4SEL1 &= ~UCB1CLK; // UCB1CLK SPI BUS operation


	P4SEL0 |= UCB1SIMO;  // UCB1SIMO SPI BUS operation
	P4SEL1 &= ~UCB1SIMO; // UCB1SIMO SPI BUS operation


	P4SEL0 |= UCB1SOMI; // UCB1SOMI SPI BUS operation
	P4SEL1 &= ~UCB1SOMI; // UCB1SOMI SPI BUS operation

	}

void Init_Port5(void) {

	P5OUT = 0x00;
	P5DIR = 0x00;

	P5SEL0 &= ~V_BAT; // GPIO operation
	P5SEL1 &= ~V_BAT; // GPIO operation
	P5OUT  &= ~V_BAT;  // Initial Value = Low / Off
	P5DIR  &= ~V_BAT;  // Direction = input


	P5SEL0 &= ~V_5_0; // GPIO operation
	P5SEL1 &= ~V_5_0; // GPIO operation
	P5OUT  &= ~V_5_0;  // Initial Value = Low / Off
	P5DIR  &= ~V_5_0;  // Direction = input


	P5SEL0 &= ~V_DAC; // GPIO operation
	P5SEL1 &= ~V_DAC; // GPIO operation
	P5OUT  &= ~V_DAC;  // Initial Value = Low / Off
	P5DIR  &= ~V_DAC;  // Direction = input


	P5SEL0 &= ~V_3_3; // GPIO operation
	P5SEL1 &= ~V_3_3; // GPIO operation
	P5OUT  &= ~V_3_3;  // Initial Value = Low / Off
	P5DIR  &= ~V_3_3;  // Direction = input


	P5SEL0 &= ~IOT_BOOT_CPU; // GPIO operation
	P5SEL1 &= ~IOT_BOOT_CPU; // GPIO operation
	P5OUT  |=  IOT_BOOT_CPU;  // Initial Value = Low / Off
	P5DIR  |=  IOT_BOOT_CPU;  // Direction = output

	}

void Init_Port6(void) {

	P6OUT = 0x00;
	P6DIR = 0x00;

	//6.0
	P6SEL0 |=  L_FORWARD; // GPIO operation
	P6SEL1 &= ~L_FORWARD; // GPIO operation
	P6DIR  |=  L_FORWARD;  // Direction = output

	//6.1
	P6SEL0 |=  R_FORWARD; // GPIO operation
	P6SEL1 &= ~R_FORWARD; // GPIO operation
	P6DIR  |=  R_FORWARD;  // Direction = output

	//6.2
	P6SEL0 |=  L_REVERSE; // GPIO operation
	P6SEL1 &= ~L_REVERSE; // GPIO operation
	P6DIR  |=  L_REVERSE;  // Direction = output

	//6.3
	P6SEL0 |=  R_REVERSE; // GPIO operation
	P6SEL1 &= ~R_REVERSE; // GPIO operation
	P6DIR  |=  R_REVERSE;  // Direction = output

	//6.4
	P6SEL0 |=  LCD_BACKLITE; // GPIO operation
	P6SEL1 &= ~LCD_BACKLITE; // GPIO operation
	P6DIR  |=  LCD_BACKLITE;

	P6SEL0 &= ~P6_5; // GPIO operation
	P6SEL1 &= ~P6_5; // GPIO operation
	P6OUT  &= ~P6_5;  // Initial Value = Low / Off
	P6DIR  &= ~P6_5;  // Direction = input


	P6SEL0 &= ~GRN_LED; // GPIO operation
	P6SEL1 &= ~GRN_LED; // GPIO operation
	P6OUT  &= ~GRN_LED;  // Initial Value = Low / Off
	P6DIR  |= GRN_LED;  // Direction = output

	}


