// BlackLine.c  – Project 10 autonomous line mode
#include "msp430.h"
#include <string.h>
#include "Include/functions.h"
#include "Include/LCD.h"
#include "Include/macros.h"
#include "Include/wheels.h"
#include "Include/timers.h"
#include "Include/ports.h"

// ADCs from your ADC module
extern volatile unsigned int ADC_Thumb;
extern volatile unsigned int ADC_Left_Detect;
extern volatile unsigned int ADC_Right_Detect;

// LCD globals
extern char display_line[4][11];
extern volatile unsigned char display_changed;
extern volatile unsigned char update_display;

static unsigned int bl_seek_start_ticks = 0;

// Timer helpers
void start_ms_timer(unsigned int ms);
unsigned char timer_done(void);

unsigned char detect_black(void);

// Emitter control (from Project)
void Emitter_On(void);
void Emitter_Off(void);


// ---------------------------------------------------------------------------
// Tunable timings (ms) – adjust on the board!
// ---------------------------------------------------------------------------
// 10–20s pauses between events (pick a value in that range)
#define BL_START_MS            5000u   // initial BL Start hold (10 s)
#define BL_EVENT_PAUSE_MS      5000u   // pauses between Intercept/Turn/Travel/Circle/Exit

// Navigation timings
#define BL_TURN_PAUSE_MS       2000u    // small pause after each nav turn (optional)

#define BL_DRIVE_OFF_PAD_MS    1200u    // First forward segment
#define BL_TURN_RIGHT_MS       1000u    // Right turns (tune)
#define BL_IGNORE_LINES_MS     2000u    // Second forward segment
#define BL_EMIT_ARM_MS         300u     // not heavily used, kept for tuning

// Line/circle timing
#define BL_TIME_TO_CIRCLE_MS   10000u    // follow time from intercept to circle (tune)
#define BL_CIRCLE_2LAPS_MS     8000u   // about 2 laps around circle (tune)

// Exit timing
#define BL_EXIT_DRIVE_MS       2000u    // drive away from circle ≥2 ft (tune)

// ---------------------------------------------------------------------------
// Internal state machine
// ---------------------------------------------------------------------------
typedef enum {
  BL_IDLE = 0,          // waiting for 'A'

  BL_START_PAUSE,       // "BL Start" (pause, then travel to line)

  // Navigation from pad to black line
  BL_DRIVE_OFF_PAD,     // 1st forward
  BL_SEEK_LINE,         // curve until black line

  // Intercept and pivot
  BL_INTERCEPT_PAUSE,   // "Intercept" pause
  BL_PIVOT,             // "BL Turn" while pivoting
  BL_POST_PIVOT_STOP,   // pause after pivot
  BL_SEEK_STEM,

  // Line travel and circle
  BL_TRAVEL_FOLLOW,     // "BL Travel" (line to circle)
  BL_TRAVEL_PAUSE,      // pause at circle before circling
  BL_CIRCLE_FOLLOW,     // "BL Circle" while circling

  // Exit and stop
  BL_EXIT_ARMED,        // "BL Exit" pause before exit drive
  BL_EXIT_DRIVE,        // "BL Exit" while exiting
  BL_STOP_FINAL         // "BL Stop" at the end
} BL_STATE_T;

static BL_STATE_T bl_state = BL_IDLE;
static unsigned char bl_exit_requested = 0;

// ---------------------------------------------------------------------------
// Small helper: write the top line for BL messages
// ---------------------------------------------------------------------------
static void bl_set_top(const char *text) {
  unsigned int i;
  for (i = 0; i < 10; i++) {
    char c = text[i];
    if (c == '\0') {
      // pad with spaces
      for (; i < 10; i++) {
        display_line[0][i] = ' ';
      }
      break;
    } else {
      display_line[0][i] = c;
    }
  }
  display_line[0][10] = '\0';
  display_changed = 1;
  update_display  = 1;
}

// ---------------------------------------------------------------------------
// API: called from TCP parser when you send 'A' command
// ---------------------------------------------------------------------------
void BlackLine_Start(void) {
  // Only start if idle or fully stopped
  if (bl_state == BL_IDLE || bl_state == BL_STOP_FINAL) {
    bl_exit_requested = 0;
    Wheels_Request_Stop();
    Wheels_Enable_LineFollow(0);
    Emitter_Off();                     // start with emitter OFF

    // Event 1: "BL Start" - while traveling to the black line
    bl_set_top("BL Start ");
    start_ms_timer(BL_START_MS);       // ~10 s before first movement
    bl_state = BL_START_PAUSE;
  }
}

// ---------------------------------------------------------------------------
// Autonomous Exit (X command)
// ---------------------------------------------------------------------------
void BlackLine_Exit(void) {
  bl_exit_requested = 1;
}

// ---------------------------------------------------------------------------
// Emergency Stop Abort (S command)
// ---------------------------------------------------------------------------
void BlackLine_Abort(void) {
  bl_state = BL_IDLE;
  bl_exit_requested = 0;

  Wheels_Enable_LineFollow(0);
  Wheels_Request_Stop();
  wheels_off();
  Emitter_Off();
}

// ---------------------------------------------------------------------------
// Main BlackLine state machine
// ---------------------------------------------------------------------------
void BlackLine_Process(void) {
  switch (bl_state) {

  case BL_IDLE:
    break;

  // -------------------------------------------------------------------------
  // Start: "BL Start" pause, then FIRST FORWARD
  // -------------------------------------------------------------------------
  case BL_START_PAUSE:
    // Continuously force "BL Start" on the top line while we are in this state
    bl_set_top("BL Start ");

    if (timer_done()) {
      // 1) First forward segment
      Wheels_Request_Forward(SLOW, SLOW);
      start_ms_timer(BL_DRIVE_OFF_PAD_MS);
      bl_state = BL_DRIVE_OFF_PAD;
    }
    break;


    // -------------------------------------------------------------------------
    // After start pause: drive off pad, then start BANANA curve + seek
    // -------------------------------------------------------------------------
  case BL_DRIVE_OFF_PAD:
    if (timer_done()) {

      // We are now starting the banana and need the sensors to see the line
      Emitter_On();
      Wheels_Request_Forward(SLOW, SLOW/2.2);   // or your tuned banana speeds
      bl_seek_start_ticks = Time_Sequence;
      bl_set_top("BL Start ");

      bl_state = BL_SEEK_LINE;
    }
    break;



  // -------------------------------------------------------------------------
  // Drive FORWARD until black line detected, then STOP
  // -------------------------------------------------------------------------
  case BL_SEEK_LINE: {
    unsigned int dt = (unsigned int)(Time_Sequence - bl_seek_start_ticks);
    // dt is in 10 ms ticks

    // Optional: keep commanding your banana speeds each time through, if desired
    // (You can also leave this out if BL_DRIVE_OFF_PAD already set a persistent speed.)
    // Wheels_Request_Forward(SLOW, SLOW/2.2);

    // Ignore early readings for ~0.5 s after starting the banana
    if (dt < 50u) {            // 50 * 10 ms = 0.5 s
      break;
    }

    if (detect_black()) {
      Wheels_Request_Stop();
      bl_set_top("Intercept ");
      start_ms_timer(BL_EVENT_PAUSE_MS);   // pause to show "Intercept"
      bl_state = BL_INTERCEPT_PAUSE;
    }
    break;
  }




  // -------------------------------------------------------------------------
  // After Intercept pause, do "BL Turn" while pivoting LEFT
  // -------------------------------------------------------------------------
  case BL_INTERCEPT_PAUSE:
    if (timer_done()) {
      // Show the user that your car is turning
      bl_set_top("BL Turn  ");

      // Start the pivot now: LEFT pivot onto the stem
      // (left wheel backward, right wheel forward)
      // Use the Wheels_Request_Pivot API from Wheels.c
      Wheels_Request_Pivot(SLOW, SLOW);      // both wheels at SLOW for pivot
      start_ms_timer(500);                  // pivot duration (tune)
      bl_state = BL_PIVOT;
    }
    break;




  case BL_PIVOT:
    if (timer_done()) {
      Wheels_Request_Stop();
      // pause between BL Turn and BL Travel
      start_ms_timer(BL_EVENT_PAUSE_MS);
      bl_state = BL_POST_PIVOT_STOP;
    }
    break;

  // -------------------------------------------------------------------------
  // After pivot: "BL Travel" while traveling along the line to the circle
  // -------------------------------------------------------------------------
  case BL_POST_PIVOT_STOP:
    if (timer_done()) {
      // After pivot: go straight first, *without* line-follow
      Wheels_Enable_LineFollow(0);
      Emitter_On();                           // <-- ensure sensors are live
      Wheels_Request_Forward(SLOW, SLOW);    // straight forward onto the stem

      bl_set_top("BL Travel ");
      bl_state = BL_SEEK_STEM;
    }
    break;


  case BL_SEEK_STEM:
    // Drive straight until we see the black line (stem)
    if (detect_black()) {
      Wheels_Request_Stop();

      // Now enable line-follow and start the timed travel-to-circle phase
      Wheels_Enable_LineFollow(1);
      Wheels_Request_Forward(SLOW, SLOW);    // base line-follow speed
      start_ms_timer(BL_TIME_TO_CIRCLE_MS);
      bl_state = BL_TRAVEL_FOLLOW;
    }
    break;



  case BL_TRAVEL_FOLLOW:
    // following the black line toward the circle
    if (timer_done()) {
      Wheels_Request_Stop();

      // Event 5: "BL Circle"
      bl_set_top("BL Circle ");
      start_ms_timer(BL_EVENT_PAUSE_MS);   // pause between Travel and Circle
      bl_state = BL_TRAVEL_PAUSE;
    }
    break;

  case BL_TRAVEL_PAUSE:
    if (timer_done()) {
      // Now actually circle for at least ~2 laps
      Wheels_Enable_LineFollow(1);
      Wheels_Request_Forward(SLOW/2, SLOW/2);
      // Keep "BL Circle" displayed while circling
      start_ms_timer(BL_CIRCLE_2LAPS_MS);
      bl_state = BL_CIRCLE_FOLLOW;
    }
    break;

  case BL_CIRCLE_FOLLOW:
    // circling with "BL Circle" on the LCD
    // Require at least 2 laps (timer_done) AND exit command (X)
    if (timer_done() && bl_exit_requested) {
      Wheels_Request_Stop();

      // Event 6: "BL Exit"
      bl_set_top("BL Exit  ");
      start_ms_timer(BL_EVENT_PAUSE_MS);   // pause before exit drive
      bl_exit_requested = 0;
      bl_state = BL_EXIT_ARMED;
    }
    break;

  // -------------------------------------------------------------------------
  // Exit and final stop
  // -------------------------------------------------------------------------
  case BL_EXIT_ARMED:
    if (timer_done()) {
      Wheels_Enable_LineFollow(0);
      Emitter_Off();

      // "BL Exit" remains on LCD while exiting the circle
      Wheels_Request_Forward(SLOW/2, SLOW/2);
      start_ms_timer(BL_EXIT_DRIVE_MS);
      bl_state = BL_EXIT_DRIVE;
    }
    break;

  case BL_EXIT_DRIVE:
    if (timer_done()) {
      Wheels_Enable_LineFollow(0);
      Wheels_Request_Stop();
      Emitter_Off();

      // Event 7: "BL Stop" - once your car has stopped
      bl_set_top("BL Stop  ");
      display_changed = 1;
      update_display  = 1;

      bl_state = BL_STOP_FINAL;
    }
    break;

  case BL_STOP_FINAL:
    // Car is stopped, "BL Stop" displayed.
    break;

  default:
    bl_state = BL_IDLE;
    break;
  }
}
