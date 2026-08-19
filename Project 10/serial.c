#include <string.h>
#include <stdio.h>
#include "msp430.h"
#include "Include/functions.h"
#include "Include/ports.h"
#include "Include/LCD.h"
#include "Include/interrupts.h"
#include "Include/macros.h"
#include "Include/serial.h"
#include "Include/wheels.h"
#include "Include/timers.h"



volatile char IOT_Ring_Rx[IOT_RING_RX_SZ];
volatile unsigned char IOT_2_PC[SMALL_RING_SIZE];
volatile unsigned int iot_rx_wr;
volatile unsigned int iot_rx_rd;
unsigned int direct_iot; // Only used it Interrupt

char process_buffer[25];
char pb_index;

volatile unsigned char PC_2_IOT[SMALL_RING_SIZE];
volatile unsigned int usb_rx_wr;
unsigned int usb_rx_rd; // Only used in Main
unsigned int direct_usb; // Only used it Interrupt
volatile char pc_ready = 0;
volatile unsigned char command_state = 0;   // 0 = normal, 1 = saw '^'

// ADC results (defined in your ADC module)
extern volatile unsigned int ADC_Thumb;
extern volatile unsigned int ADC_Left_Detect;
extern volatile unsigned int ADC_Right_Detect;

// ----- SSID/IP Capture Buffers -----
char ssid_buffer[80];
unsigned int ssid_index = 0;
volatile unsigned char capturing_ssid = 0;
volatile unsigned char ssid_newlines = 0;
volatile unsigned char parse_ssid = 0;

char ip_buffer[80];
unsigned int ip_index = 0;
volatile unsigned char ip_newlines = 0;
volatile unsigned char capturing_ip = 0;
volatile unsigned char parse_ip = 0;

// Parsed final strings (for LCD)
char ssid_string[16];
char ip_part1[16];
char ip_part2[16];

volatile unsigned char ipd_state = 0;
char ipd_buffer[64];
unsigned int ipd_index = 0;
volatile unsigned char tcp_message_ready = 0;

volatile char fram_cmd_pending = 0;
volatile char fram_cmd_letter = 0;





void Init_Serial_UCA0(char speed){
//------------------------------------------------------------------------------
// TX error (%) RX error (%)
// BRCLK Baudrate UCOS16 UCBRx UCFx UCSx 	neg   pos   neg  pos
// 8000000 4800 	1 	104 	2 	0xD6 	-0.08 0.04 -0.10 0.14
// 8000000 9600 	1 	52 		1 	0x49 	-0.08 0.04 -0.10 0.14
// 8000000 19200 	1 	26 		0 	0xB6 	-0.08 0.16 -0.28 0.20
// 8000000 57600 	1 	8 		10 	0xF7 	-0.32 0.32 -1.00 0.36
// 8000000 115200 	1 	4 		5 	0x55 	-0.80 0.64 -1.12 1.76
// 8000000 460800 	0   17 		0 	0x4A 	-2.72 2.56 -3.76 7.28
//------------------------------------------------------------------------------
// Configure eUSCI_A0 for UART mode
	UCA0CTLW0 = 0;
	UCA0CTLW0 |= UCSWRST ;
	UCA0CTLW0 |= UCSSEL__SMCLK;
	UCA0CTLW0 &= ~UCMSB;
	UCA0CTLW0 &= ~UCSPB;
	UCA0CTLW0 &= ~UCPEN;

	UCA0CTLW0 &= ~UCSYNC;
	UCA0CTLW0 &= ~UC7BIT;
	UCA0CTLW0 |= UCMODE_0;

    if (speed == 1) {
        // 9600 baud
        UCA0BRW   = 52;
        UCA0MCTLW = 0x4911;
    } else {
        // 115,200 baud
        UCA0BRW   = 4;
        UCA0MCTLW = 0x5551;
    }

	UCA0CTLW0 &= ~UCSWRST ; // release from reset
	UCA0TXBUF = 0x00; // Prime the Pump
	UCA0IE |= UCRXIE; // Enable RX interrupt
//----
}

void Init_Serial_UCA1(void){
//------------------------------------------------------------------------------
// Configure eUSCI_A1 for UART mode at 115200 baud, 8-N-1, using SMCLK = 8 MHz
//------------------------------------------------------------------------------
    UCA1CTLW0 = 0;              // Clear any previous settings
    UCA1CTLW0 |= UCSWRST;       // Put eUSCI_A1 into software reset
    UCA1CTLW0 |= UCSSEL__SMCLK; // Select SMCLK as clock source (8 MHz)

    // Frame format: 8 data bits, no parity, 1 stop bit, LSB first, UART mode
    UCA1CTLW0 &= ~UCMSB;        // LSB first
    UCA1CTLW0 &= ~UCSPB;        // One stop bit
    UCA1CTLW0 &= ~UCPEN;        // No parity
    UCA1CTLW0 &= ~UCSYNC;       // Asynchronous UART mode
    UCA1CTLW0 &= ~UC7BIT;       // 8-bit data
    UCA1CTLW0 |= UCMODE_0;      // UART mode

    // Baud rate settings for 115200 @ 8 MHz (same table you used for UCA0)
    UCA1BRW   = 4;              // Divider
    UCA1MCTLW = 0x5551;         // Modulation pattern

    UCA1CTLW0 &= ~UCSWRST;      // Take eUSCI_A1 out of reset
    UCA1IE    |= UCRXIE;        // Enable RX interrupt so our ISR will run
    pc_ready = 0;
}

// Send a null-terminated string to the IoT module synchronously (no ring buffer)
static void IOT_Send_Blocking(const char *s) {
    while (*s) {
        while (!(UCA0IFG & UCTXIFG)) {
            ; // wait for TX buffer empty
        }
        UCA0TXBUF = *s++;
    }
}


void PC_send_char(char c){
  // Wait until the UCA1 transmit buffer is ready, then send one character
  while(!(UCA1IFG & UCTXIFG));   // UCTXIFG set when TX buffer empty
  UCA1TXBUF = c;
}

void PC_send_string(char *s){
  // Only send if the PC has talked to us at least once
  if(!pc_ready){
    return;
  }

  // Send characters until we hit the string terminator '\0'
  while(*s != '\0'){
    PC_send_char(*s);
    s++;
  }
}

// Send a null-terminated string to the IoT module (UCA0)
void IOT_Transmit_String(const char *s) {
    unsigned int i;

    for(i = 0; s[i] != '\0'; i++) {
        PC_2_IOT[usb_rx_wr++] = s[i];
        if (usb_rx_wr >= sizeof(PC_2_IOT)) {
            usb_rx_wr = BEGINNING;
        }
    }

    // Kick the TX interrupt so characters start transmitting
    UCA0IE |= UCTXIE;
}


// Send an unsigned int to the PC as decimal ASCII (0..65535)
void PC_send_uint(unsigned int value){
  char buf[6];      // max "65535" + '\0'
  int i = 0;

  if(value == 0){
    PC_send_char('0');
    return;
  }

  // build digits in reverse
  while(value > 0 && i < (int)sizeof(buf)-1){
    buf[i++] = (value % 10U) + '0';
    value /= 10U;
  }

  // send in correct order
  while(i > 0){
    PC_send_char(buf[--i]);
  }
}

void IOT_Request_SSID(void){
    IOT_Transmit_String("AT+CWJAP?\r\n");
}

void IOT_Request_IP(void){
    IOT_Transmit_String("AT+CIFSR\r\n");
}

void IOT_Ping_Keepalive(void) {
    IOT_Transmit_String("AT+PING=\"www.google.com\"\r\n");
}

void Start_Capture_SSID(void){
    ssid_index = 0;
    ssid_newlines = 0;
    capturing_ssid = 1;
}

void Start_Capture_IP(void){
    unsigned int i;

    ip_index = 0;
    ip_newlines = 0;
    capturing_ip = 1;

    // Clear any old junk out of the buffer
    for(i = 0; i < sizeof(ip_buffer); i++){
        ip_buffer[i] = '\0';
    }
}



void Parse_SSID(void){
    // Look for +CWJAP:"SSID"
    char *p = strstr(ssid_buffer, "+CWJAP:\"");
    if(!p) return;

    p += 8; // skip +CWJAP:"

    unsigned int i = 0;
    while(*p != '"' && i < 15){
        ssid_string[i++] = *p++;
    }
    ssid_string[i] = '\0';

}

void Parse_IP(void){
    // Look for STAIP
    char *p = strstr(ip_buffer, "STAIP,\"");
    if(!p) return;

    p += 7; // skip STAIP,"

    char ip_full[20];
    unsigned int j=0;

    while(*p != '"' && j < 19){
        ip_full[j++] = *p++;
    }
    ip_full[j] = '\0';

    // Split IP into two LCD lines
    char *token1 = strtok(ip_full, ".");
    char *token2 = strtok(NULL, ".");
    char *token3 = strtok(NULL, ".");
    char *token4 = strtok(NULL, ".");

    sprintf(ip_part1, "%s.%s.", token1, token2);
    sprintf(ip_part2, "%s.%s",  token3, token4);
}

void IOT_Start_TCP_Server(void) {
    static unsigned char server_started = 0;

    if (!server_started) {
        // 1) Allow multiple TCP connections
        IOT_Send_Blocking("AT+CIPMUX=1\r\n");
        start_ms_timer(200);                 // wait ~200 ms
        while (!timer_done()) { ; }

        // 2) Start a TCP server on port 8081
        IOT_Send_Blocking("AT+CIPSERVER=1,8081\r\n");
        start_ms_timer(300);                 // wait ~300 ms
        while (!timer_done()) { ; }

        server_started = 1;
    }

    // 3) Ask for IP address so we can display it
    Start_Capture_IP();                      // tell ISR to capture CIFSR reply
    IOT_Send_Blocking("AT+CIFSR\r\n");
    // (No need for a delay here; the reply is handled asynchronously
    //  by the ISR and later by IOT() → Parse_IP() → Display_Network_Info())
}






#pragma vector = EUSCI_A0_VECTOR
__interrupt void eUSCI_A0_ISR(void){
//------------------------------------------------------------------------------
// Echo back RXed character, confirm TX buffer is ready first
	unsigned int temp;
switch(__even_in_range(UCA0IV,0x08)){
	case 0: // Vector 0 - no interrupt
		break;

	case 2:{
		temp = iot_rx_wr++;
		IOT_2_PC[temp] = UCA0RXBUF;		//rx -> IOT_2_PC character array

	    char c = IOT_2_PC[temp];

	    // ----- Step 55: Detect incoming +IPD packets -----
	    switch(ipd_state) {

	    case 0: // WAIT FOR '+'
	        if(c == '+') {
	            ipd_state = 1;
	        }
	        break;

	    case 1: // GOT '+', EXPECT 'I'
	        if(c == 'I') ipd_state = 2;
	        else ipd_state = 0;
	        break;

	    case 2: // GOT "I", EXPECT 'P'
	        if(c == 'P') ipd_state = 3;
	        else ipd_state = 0;
	        break;

	    case 3: // GOT "IP", EXPECT 'D'
	        if(c == 'D') ipd_state = 4;
	        else ipd_state = 0;
	        break;

	    case 4: // Inside: +IPD,<id>,<length>:
	        if(c == ':') {
	            ipd_index = 0;
	            ipd_state = 5;  // Start collecting data
	        }
	        break;

	    case 5: // Collect DATA until newline OR buffer full
	        if(c == '\n' || ipd_index >= sizeof(ipd_buffer)-1) {
	            ipd_buffer[ipd_index] = '\0';   // Null-terminate
	            ipd_state = 0;
	            // Signal main() that a full TCP message arrived
	            tcp_message_ready = 1;
	        } else {
	        	if(ipd_index < sizeof(ipd_buffer)-1){
	        	    ipd_buffer[ipd_index++] = c;
	        	}
	        }
	        break;
	    }


	    // SSID capture: grab
	    if(capturing_ssid){
	        if(ssid_index < sizeof(ssid_buffer) - 1){
	            ssid_buffer[ssid_index++] = c;
	        }
	        if(c == '\n'){
	            ssid_newlines++;
	            if(ssid_newlines >= 2){
	                ssid_buffer[ssid_index] = '\0';
	                capturing_ssid = 0;
	                parse_ssid = 1;
	            }
	        }
	    }

	    // IP capture: grab up to 4 lines so we definitely see STAIP,"x.x.x.x"
	    if(capturing_ip){
	        if(ip_index < sizeof(ip_buffer) - 1){
	            ip_buffer[ip_index++] = c;
	        }
	        if(c == '\n'){
	            ip_newlines++;
	            if(ip_newlines >= 4){   // echo line + STAIP line + STAMAC line + OK
	                ip_buffer[ip_index] = '\0';
	                capturing_ip = 0;
	                parse_ip = 1;
	            }
	        }
	    }




	    if(iot_rx_wr >= sizeof(IOT_2_PC)) {
			iot_rx_wr = 0;
		}
		UCA1IE |= UCTXIE; // Enable Tx interrupt
	}
	break;

	case 4:                     // Vector 4 - TXIFG (IoT transmit)
	    UCA0TXBUF = PC_2_IOT[direct_iot++];     // send next byte to IoT

	    if (direct_iot >= sizeof(PC_2_IOT)) {   // wrap ring buffer
	        direct_iot = BEGINNING;
	    }

	    if (direct_iot == usb_rx_wr) {          // nothing left to send
	        UCA0IE &= ~UCTXIE;                  // disable TX interrupt
	    }
	    break;


	default: break;
	}
}

#pragma vector=EUSCI_A1_VECTOR
__interrupt void eUSCI_A1_ISR(void){
//------------------------------------------------------------------------------
// PC side (USB, UCA1) RX/TX ISR
//------------------------------------------------------------------------------
  switch(__even_in_range(UCA1IV,0x08)){
  case 0:                         // no interrupt
    break;

  case 2: {                       // RXIFG - char from PC
      char c = UCA1RXBUF;
      pc_ready = 1;               // once PC talks, allow FRAM -> PC prints

      if(command_state == 0){
          // Normal mode: watch for start of FRAM-only command
          if(c == '^'){
              command_state = 1;  // next char is the command letter
          } else {
              // Pass-through: send to IoT via ring buffer
              unsigned int temp = usb_rx_wr++;
              PC_2_IOT[temp] = c;
              if(usb_rx_wr >= sizeof(PC_2_IOT)){
                  usb_rx_wr = BEGINNING;
              }
              UCA0IE |= UCTXIE;   // kick off UCA0 TX
          }
      } else {
          // command_state == 1 : this char is the command after '^'
          command_state = 0;      // back to normal after this

          if(c == '^'){           // ^^
              PC_send_string("I'm here\r\n");
          }  else if(c == 'F'){
        	    fram_cmd_letter = 'F';
        	    fram_cmd_pending = 1;
        	} else if(c == 'S'){
        	    fram_cmd_letter = 'S';
        	    fram_cmd_pending = 1;
        	} else if(c == 'W'){
        	    fram_cmd_letter = 'W';
        	    fram_cmd_pending = 1;
        	} else if(c == 'D'){    // ^D -> dump ADC values to PC
              PC_send_string("Thumb=");
              PC_send_uint(ADC_Thumb);

              PC_send_string(" L=");
              PC_send_uint(ADC_Left_Detect);

              PC_send_string(" R=");
              PC_send_uint(ADC_Right_Detect);

              PC_send_string("\r\n");
          } else if(c == 'I'){    // ^I -> send canned IoT command
              const char *cmd = "AT\r\n";
              unsigned int i;
              for(i = 0; cmd[i] != '\0'; i++){
                  unsigned int temp = usb_rx_wr++;
                  PC_2_IOT[temp] = cmd[i];
                  if(usb_rx_wr >= sizeof(PC_2_IOT)){
                      usb_rx_wr = BEGINNING;
                  }
              }
              UCA0IE |= UCTXIE;   // kick off transmit to IoT

          }  else {
              // Not a FRAM-only command: forward '^' and this char to IoT
              unsigned int temp;

              temp = usb_rx_wr++;
              PC_2_IOT[temp] = '^';
              if(usb_rx_wr >= sizeof(PC_2_IOT)){
                  usb_rx_wr = BEGINNING;
              }

              temp = usb_rx_wr++;
              PC_2_IOT[temp] = c;
              if(usb_rx_wr >= sizeof(PC_2_IOT)){
                  usb_rx_wr = BEGINNING;
              }

              UCA0IE |= UCTXIE;
          }
      }
  } break;

  case 4: {                       // TXIFG - FRAM sending to PC
      UCA1TXBUF = IOT_2_PC[direct_usb++];    // send next byte to PC

      if (direct_usb >= sizeof(IOT_2_PC)) {
          direct_usb = BEGINNING;            // wrap ring buffer
      }

      if (direct_usb == iot_rx_wr) {         // done sending everything
          UCA1IE &= ~UCTXIE;                 // disable TX interrupt
      }
  } break;



  default:
      break;
  }
}



