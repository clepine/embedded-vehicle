#include  "msp430.h"
#include  "Include/ports.h"
#include  "Include/functions.h"
#include  "Include/wheels.h"
#include  "Include/timers.h"
#include  "Include/macros.h"
#include "Include/interrupts.h"


volatile WHEELS_STATE_T requested_move = IDLE; // slide’s switch variable
volatile unsigned char  forward_request = 0;
volatile unsigned char  reverse_request = 0;
unsigned int            wheels_stop_timer = 0;

static unsigned int cmd_left  = WHEEL_OFF;
static unsigned int cmd_right = WHEEL_OFF;

static void led_red_on(void)  { P1OUT |= RedLED; }
static void led_red_off(void) { P1OUT &= ~RedLED; }

// Are both reverse CCRs currently OFF?
static unsigned char reverse_clear(void) {
  return (LEFT_REVERSE_SPEED == WHEEL_OFF) && (RIGHT_REVERSE_SPEED == WHEEL_OFF);
}

// Are both forward CCRs currently OFF?
static unsigned char forward_clear(void) {
  return (LEFT_FORWARD_SPEED == WHEEL_OFF) && (RIGHT_FORWARD_SPEED == WHEEL_OFF);
}

// Safe apply for forward motion; returns 1 if applied, 0 if blocked for safety
static unsigned char apply_forward(unsigned int L, unsigned int R) {
  if (!reverse_clear()) {             // opposite direction still nonzero? -> ERROR path per slides
    led_red_on();                     // indicate safety violation
    requested_move = Initiate_Stop;   // do NOT “just turn it off”; start dead-time first
    return 0;
  }
  led_red_off();
  LEFT_FORWARD_SPEED  = L;
  RIGHT_FORWARD_SPEED = R;
  return 1;
}

// Safe apply for reverse motion
static unsigned char apply_reverse(unsigned int L, unsigned int R) {
  if (!forward_clear()) {
    led_red_on();
    requested_move = Initiate_Stop;
    return 0;
  }
  led_red_off();
  LEFT_REVERSE_SPEED  = L;
  RIGHT_REVERSE_SPEED = R;
  return 1;
}

// Ensure everything is off (used during Initiate_Stop)
void all_wheels_off(void) {
  LEFT_FORWARD_SPEED  = WHEEL_OFF;
  RIGHT_FORWARD_SPEED = WHEEL_OFF;
  LEFT_REVERSE_SPEED  = WHEEL_OFF;
  RIGHT_REVERSE_SPEED = WHEEL_OFF;
}

void wheels_off(void) {
  all_wheels_off();           // zero all CCRs
  forward_request = 0;        // clear pending requests
  reverse_request = 0;
  requested_move  = IDLE;     // park the slide-state machine
}

void Wheels_Request_Forward(unsigned int left_duty, unsigned int right_duty) {
  cmd_left = left_duty;
  cmd_right = right_duty;
  forward_request = 1;
  reverse_request = 0;
  requested_move = Configure_Wheel_Speeds;
}

void Wheels_Request_Reverse(unsigned int left_duty, unsigned int right_duty) {
  cmd_left = left_duty;
  cmd_right = right_duty;
  reverse_request = 1;
  forward_request = 0;
  requested_move = Configure_Wheel_Speeds;
}

void Wheels_Request_Stop(void) {
  forward_request = 0;
  reverse_request = 0;
  requested_move  = Initiate_Stop;
}

static unsigned int clamp_u16(unsigned int v, unsigned int lo, unsigned int hi){
  if (v < lo) v = lo;
  if (v > hi) v = hi;
  return v;
}

//======================================================================
//  Wheels_Process  --  All wheel CCR updates go through here!
//======================================================================
void Wheels_Process(void) {
  switch (requested_move) {

    case IDLE: // wait for a request
      if (forward_request || reverse_request) {
        requested_move = Configure_Wheel_Speeds;
      }
      break;

    case Configure_Wheel_Speeds:
      if (forward_request) {
        requested_move = Forward_Move_Start;
      } else if (reverse_request) {
        requested_move = Reverse_Move_Start;
      } else {
        requested_move = Stop;
      }
      break;

    case Forward_Move_Start:
      // (Step 2 will write CCR forwards here)
    	if (apply_forward(cmd_left, cmd_right)) {
    	    requested_move = Forward_Adjust;
    	  }
      break;

    case Forward_Adjust: {

      // If left/right commanded duties are NOT equal (e.g. turn L/R from TCP),
      // do NOT do line-following. Just keep the commanded speeds.
      if (cmd_left != cmd_right) {
        unsigned int targetL = cmd_left;
        unsigned int targetR = cmd_right;

        // Clamp to legal PWM range
        targetL = clamp_u16(targetL, WHEEL_OFF, FAST);
        targetR = clamp_u16(targetR, WHEEL_OFF, FAST);

        if (apply_forward(targetL, targetR)) {
          if (!forward_request) {
            requested_move = Initiate_Stop;
          }
        }
        break; // finished this adjustment step
      }

      // ----------------------------------------------------------------
      // Original line-following logic (only when both wheels same speed)
      // ----------------------------------------------------------------

      // --- Compute bits using your thumbwheel-based thresholding ---
      unsigned int thr    = ADC_Thumb;
      const unsigned int margin = 120;  // tune 80..200 as needed
      unsigned char Lbit  = (ADC_Left_Detect  > (thr + margin)) ? 1 : 0;
      unsigned char Rbit  = (ADC_Right_Detect > (thr + margin)) ? 1 : 0;

      // --- Choose target duties (baseline = SLOW) ---
      unsigned int targetL = SLOW;
      unsigned int targetR = SLOW;

      // Simple, stable steering rules:
      //  - L=1, R=0 -> push RIGHT
      //  - R=1, L=0 -> push LEFT
      //  - both 0 or both 1 -> straight-ish
      if (Lbit && !Rbit) {
        // drifting over left edge -> bias to the right
        targetL = SLOW / 2;           // reduce left
        targetR = FAST;               // boost right
      } else if (Rbit && !Lbit) {
        // drifting over right edge -> bias to the left
        targetL = FAST;               // boost left
        targetR = SLOW / 2;           // reduce right
      } else {
        // both 0 or both 1 -> near center or wide: keep straight
        // (optional) small bias if you want
        // targetL = SLOW; targetR = SLOW - (SLOW/4);
      }

      // Clamp to legal PWM range
      targetL = clamp_u16(targetL, WHEEL_OFF, FAST);
      targetR = clamp_u16(targetR, WHEEL_OFF, FAST);

      // Apply forward safely (lecture safety will gate direction changes)
      if (apply_forward(targetL, targetR)) {
        if (!forward_request) {
          requested_move = Initiate_Stop;
        }
      }
      break;
    }



    case Reverse_Move_Start:
      if (apply_reverse(cmd_left, cmd_right)) {
        requested_move = Reverse_Adjust;
      }
      break;

    case Reverse_Adjust:
      if (apply_reverse(cmd_left, cmd_right)) {
        if (!reverse_request) {
          requested_move = Initiate_Stop;
        }
      }
      break;

    case Initiate_Stop:
      // Start dead-time (≥50 ms), and be sure ALL CCRs are OFF during the dead-time
      all_wheels_off();
      wheels_stop_timer = Time_Sequence;
      requested_move = Stop;
      break;

    case Stop:
      // Wait >= 50ms of dead-time before declaring safe/idle
      if ((unsigned int)(Time_Sequence - wheels_stop_timer) >= 5) { // 5 * 10ms
        requested_move  = IDLE;
        forward_request = 0;
        reverse_request = 0;
        led_red_off();
      }
      break;

    default:
      requested_move = IDLE;
      break;
  }
}





