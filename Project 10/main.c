//------------------------------------------------------------------------------
//
//  Description: This file contains the Main Routine - "While" Operating System
//
//  Jim Carlson
//  Jan 2023
//  Built with Code Composer Version: CCS12.4.0.00007_win64
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
#include  "msp430.h"
#include  <string.h>
#include  "Include/functions.h"
#include  "Include/LCD.h"
#include  "Include/macros.h"
#include  "Include/ports.h"
#include  "Include/wheels.h"
#include  "Include/interrupts.h"
#include  "Include/timers.h"
#include  "Include/serial.h"
#include  "Include/Switches.h"



// Function Prototypes
void main(void);
void Init_Conditions(void);
void Display_Process(void);
void Init_LEDs(void);
void Carlson_StateMachine(void);

  // Global Variables
volatile char slow_input_down;
unsigned char display_mode;
unsigned int test_value;
char chosen_direction;
char change;
extern char display_line[4][11];
extern volatile unsigned char display_changed;
extern unsigned int currentTime;



unsigned int wheel_move;
char forward;

//black line

extern volatile unsigned char sw1_pressed_flag;   // set in the SW1 ISR

// If the compiler warns about implicit declarations of these, forward-declare them:
void HEXtoBCD(int);
void adc_line(unsigned char row, unsigned char col);
void start_ms_timer(unsigned int ms);
unsigned char timer_done(void);
unsigned char detect_black(void);
void Init_ADC(void);


// Set by the UCA1 RX interrupt
volatile char last_pc_char = 0;
volatile unsigned char pc_char_flag = 0;


void IOT_Reset(void);
void Start_Capture_SSID(void);
void Start_Capture_IP(void);
void IOT_Request_SSID(void);
void IOT_Request_IP(void);
void Parse_SSID(void);
void Parse_IP(void);

void Process_TCP_Command(void);


extern volatile unsigned char parse_ssid;
extern volatile unsigned char parse_ip;
extern char ssid_string[16];
extern char ip_part1[16];
extern char ip_part2[16];
unsigned char request_ip_after_ssid = 0;

extern volatile unsigned char tcp_message_ready;
extern char ipd_buffer[64];

extern volatile char fram_cmd_pending;
extern volatile char fram_cmd_letter;

static unsigned int current_pad = 0;
static void Display_Arrived_Pad(unsigned int pad);






void IOT_Reset(void){

  P3OUT &= ~IOT_EN;          // IOT_EN low

  start_ms_timer(150);
  while(!timer_done());

  P3OUT |= IOT_EN;
}

void Display_Network_Info(void){
    unsigned int row, col;

    // Clear all 4 lines
    for(row = 0; row < 4; row++){
        for(col = 0; col < 10; col++){
            display_line[row][col] = ' ';
        }
        display_line[row][10] = '\0';
    }

    // Line 1: SSID
    for(col = 0; col < 10 && ssid_string[col] != '\0'; col++){
        display_line[0][col] = ssid_string[col];
    }

    // Line 2: "IP address"
    {
        const char *label = "IP address";
        for(col = 0; col < 10 && label[col] != '\0'; col++){
            display_line[1][col] = label[col];
        }
    }

    // Line 3: ip_part1
    for(col = 0; col < 10 && ip_part1[col] != '\0'; col++){
        display_line[2][col] = ip_part1[col];
    }

    // Line 4: ip_part2
    for(col = 0; col < 10 && ip_part2[col] != '\0'; col++){
        display_line[3][col] = ip_part2[col];
    }

    display_changed = 1;
    update_display  = 1;
}





// ---------------------------------------------------------------------------
// Project 9/10 TCP Command Parser
// Format: ^PPPPDTTTT
// PPPP = 4-digit PIN (CMD_PIN)
// D    = direction: F,B,L,R,A,X
// TTTT = duration units (100 ms)
//   F/B/L/R => duration used
//   A/X     => autonomous; duration ignored
// ---------------------------------------------------------------------------
void Process_TCP_Command(void){

    char *p = ipd_buffer;
    unsigned char arrived_flag = 0;

    while(1){
        // 1) Find the next '^' in this +IPD payload
        while(*p && *p != '^'){
            p++;
        }
        if(*p != '^'){
            // No more commands in this buffer
            break;
        }

        char *cmd_start = p;    // remember where this command begins
        p++;                    // move past '^'

        // 2) Check the 4-digit PIN
        if (strncmp(p, IOT_PIN, IOT_PIN_LEN) != 0){
             PC_send_string("TCP: bad PIN\r\n");
             break;
        }
        p += IOT_PIN_LEN;

        // 3) Get direction character
        char dir = *p++;
        if(dir == '\0'){
            PC_send_string("TCP: missing direction\r\n");
            break;
        }

        // 4) Parse duration digits (variable length: 5, 10, 200...)
        unsigned int duration = 0;
        if(*p < '0' || *p > '9'){
            PC_send_string("TCP: missing duration\r\n");
            break;
        }
        while(*p >= '0' && *p <= '9'){
            duration = duration * 10u + (unsigned int)(*p - '0');
            p++;
        }
        if(duration == 0){
            PC_send_string("TCP: zero duration\r\n");
            break;
        }

        // Convert duration units to milliseconds (100 ms units)
        unsigned int ms = duration * 100u;
        unsigned char timed_motion = 1;   // F/B/L/R use this, A/X do not

        // 5) Show THIS command in BIG middle line on LCD
        lcd_BIG_mid();

        // Copy from this '^' up to the next '^' or end-of-line (max 10 chars)
        {
            char *q = cmd_start;
            int i;
            for(i = 0; i < 10 && *q && *q != '^' && *q != '\r' && *q != '\n'; i++, q++){
                display_line[1][i] = *q;
            }
            for(; i < 10; i++){
                display_line[1][i] = ' ';
            }
            display_line[1][10] = '\0';
        }
        display_changed = 1;
        update_display  = 1;

        // 6) Drive wheels based on direction
        switch(dir){
        case 'F':
        case 'f':
            Wheels_Request_Forward(SLOW, SLOW);
            break;

        case 'B':
        case 'b':
            Wheels_Request_Reverse(SLOW, SLOW);
            break;

        case 'L':
        case 'l':
            Wheels_Request_Forward(0, SLOW);
            break;

        case 'R':
        case 'r':
            Wheels_Request_Forward(SLOW, 0);
            break;

        // Autonomous start (pad 8 → banana → line → circle)
        case 'A':
        case 'a':
            BlackLine_Start();
            timed_motion = 0;          // do NOT run blocking timer here
            break;

        // Autonomous exit (after 2+ laps, TA tells you to exit)
        case 'X':
        case 'x':
            BlackLine_Exit();
            timed_motion = 0;          // do NOT run blocking timer here
            break;
        case 'S':
        case 's':
            Wheels_Request_Stop();     // clear forward/reverse requests
            wheels_off();              // immediately stop PWM outputs
            BlackLine_Abort();         // cancel autonomous state machine
            timed_motion = 0;          // no blocking timer
            break;
        case 'P':
        case 'p':
            // increment pad number, wrap 0..8
            current_pad++;
            if (current_pad > 8) {
                current_pad = 0;
            }

            Display_Arrived_Pad(current_pad);
            timed_motion = 0;          // no wheel motion for P
            arrived_flag = 1;          // remember we changed pad display
            break;

        default:
            PC_send_string("TCP: bad direction\r\n");
            wheels_off();
            lcd_4line();
            Display_Network_Info();
            return;
        }

        // 7) Run this movement for the requested time (ONLY for F/B/L/R)
        if (timed_motion) {
            start_ms_timer(ms);
            while(!timer_done()){
                Wheels_Process();
                Switches_Process();
            }

            // 8) Stop wheels before looking for the NEXT '^'
            wheels_off();
        }
    }

    // Done with all commands in this +IPD buffer: restore SSID/IP screen
    lcd_4line();
    if (!arrived_flag) {
        // Normal case: restore the SSID/IP network screen
        Display_Network_Info();
    }
}




void IOT(void) {


	static unsigned int last_ping_ticks = 0;   // Time_Sequence is 10 ms ticks

	// Only ping if Time_Sequence has advanced and it's been ~30s
	if ((unsigned int)(Time_Sequence - last_ping_ticks) > 1000) {  // 3000 * 10 ms = 30 s
		IOT_Ping_Keepalive();
		last_ping_ticks = Time_Sequence;
	}
  // ---------------------------------------------------------
  // 1. Handle SW1/2 event (Code Review: use sw1_pressed_flag
  //    set in PORT4 ISR / Timer0 debounce in interrupts.c)
  // ---------------------------------------------------------
  if (sw1_pressed_flag) {
    sw1_pressed_flag = 0;        // clear flag so we only handle once

    // User pressed SW1: request SSID first, then IP
    Start_Capture_SSID();
    IOT_Request_SSID();
    request_ip_after_ssid = 1;   // after SSID, automatically request IP
  }

  if(sw2_position == PRESSED) {
      sw2_position = RELEASED;       // clear latch

      // Run the server setup
      IOT_Start_TCP_Server();        // in serial.c
  }

  // ---------------------------------------------------------
  // 2. Handle FRAM-only commands (^F, ^S, ^W) flagged in
  //    the UCA1 RX ISR in serial.c
  // ---------------------------------------------------------
  if (fram_cmd_pending) {
    char cmd = fram_cmd_letter;
    fram_cmd_pending = 0;

    if (cmd == 'F') {
      Init_Serial_UCA0(0);        // 115,200 to IoT
      PC_send_string("115,200\r\n");
    } else if (cmd == 'S') {
      Init_Serial_UCA0(1);        // 9,600 to IoT
      PC_send_string("9,600\r\n");
    } else if (cmd == 'W') {
      Wheels_Request_Forward(SLOW, SLOW);
    }
  }

  // ---------------------------------------------------------
  // 3. SSID response ready from IoT
  //    (parse_ssid set in UCA0 RX ISR when we captured +CWJAP?)
  // ---------------------------------------------------------
  if (parse_ssid) {
    parse_ssid = 0;
    Parse_SSID();                 // fills ssid_string[]

    if (request_ip_after_ssid) {
      request_ip_after_ssid = 0;
      Start_Capture_IP();
      IOT_Request_IP();
    }
  }

  // ---------------------------------------------------------
  // 4. IP response ready from IoT
  // ---------------------------------------------------------
  if (parse_ip) {
    parse_ip = 0;
    Parse_IP();                   // fills ip_part1[] and ip_part2[]
    Display_Network_Info();       // copies SSID/IP into display_line[] and sets update_display
  }

  // ---------------------------------------------------------
  // 5. TCP command from +IPD (ipd_buffer[] filled in UCA0 RX ISR)
  // ---------------------------------------------------------
  if (tcp_message_ready) {
    tcp_message_ready = 0;
    Process_TCP_Command();        // parses ^PPPPDTTTT and drives wheels
  }
}


static void Display_Arrived_Pad(unsigned int pad) {
    unsigned int i;

    // Clamp to 0–8 for safety
    if (pad > 8) {
        pad = 8;
    }

    // Clear just line 0, leave other lines (IP, etc.) alone
    for (i = 0; i < 10; i++) {
        display_line[0][i] = ' ';
    }

    // "Arrived 0X" (00..08)
    display_line[0][0] = 'A';
    display_line[0][1] = 'r';
    display_line[0][2] = 'r';
    display_line[0][3] = 'i';
    display_line[0][4] = 'v';
    display_line[0][5] = 'e';
    display_line[0][6] = 'd';
    display_line[0][7] = ' ';
    display_line[0][8] = '0';                    // tens digit
    display_line[0][9] = (char)('0' + pad);      // ones digit: 0..8

    display_changed = 1;
    update_display  = 1;
}






//void main(void){
void main(void){
//    WDTCTL = WDTPW | WDTHOLD;   // stop watchdog timer

//------------------------------------------------------------------------------
// Main Program
// This is the main routine for the program. Execution of code starts here.
// The operating system is Back Ground Fore Ground.
//
//------------------------------------------------------------------------------
  PM5CTL0 &= ~LOCKLPM5;
// Disable the GPIO power-on default high-impedance mode to activate
// previously configured port settings

  Init_Ports();                        // Initialize Ports
  Init_Clocks();                       // Initialize Clock System
  Init_ADC();
  Init_Conditions();                   // Initialize Variables and Initial Conditions
  Init_Timers();                       // Initialize Timers
  all_wheels_off();					   // wheels off to start
  wheels_off();
  Init_LCD();                          // Initialize LCD

  iot_rx_wr = 0;
  iot_rx_rd = 0;
  usb_rx_wr  = 0;
  usb_rx_rd  = 0;
  direct_iot = 0;
  direct_usb = 0;


  Init_Serial_UCA0(0);      // sets SMCLK source, 8N1 UART mode, enables RX IE
  Init_Serial_UCA1();    // Set up PC USB serial at 115200 8-N-1
  __enable_interrupt();
  IOT_Reset();


//P2OUT &= ~RESET_LCD;
  display_changed = 1;
  update_display = 1;    //bypass first 200ms
  Display_Process();   //push one clean frame


  //wheel_move = 0;
  //forward = TRUE;



//------------------------------------------------------------------------------
// Begining of the "While" Operating System
//------------------------------------------------------------------------------
  //unsigned int step = 0;
  //unsigned int beginTime = 0;

  //------------------------------------------------------------------------------
  // Beginning of the "While" Operating System
  //------------------------------------------------------------------------------
  while(ALWAYS) {
    //Carlson_StateMachine();
    P3OUT ^= TEST_PROBE;
    Switches_Process();
    Display_Process();
    BlackLine_Process();
    Wheels_Process();
    IOT();


   }   // end main
}






