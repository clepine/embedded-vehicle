#define ALWAYS                  (1)
#define RESET_STATE             (0)
#define RedLED              (0x01) // RED LED 0
#define GRN_LED              (0x40) // GREEN LED 1
#define TEST_PROBE           (0x01) // 0 TEST PROBE
#define TRUE                 (0x01) //
#define P4PUD (P4OUT)

#define TB0CCR0_INTERVAL     (5000u) //every 10ms
#define DEBOUNCE_MS			 (1000u) //1 second debounce
#define BASE_TICK_MS		 (10u)   //CCR0 base tick
#define TICKS_PER_200MS		 (200u/BASE_TICK_MS) //20
#define DEBOUNCE_TICKS       (DEBOUNCE_MS / BASE_TICK_MS)   // 1000 ms / 10 ms = 100

// ---- PMW ALIASES -----
#define PWM_PERIOD            (TB3CCR0)
#define LEFT_FORWARD_SPEED    (TB3CCR1)   // TB3.1 -> P6.0
#define RIGHT_FORWARD_SPEED   (TB3CCR2)   // TB3.2 -> P6.1
#define LEFT_REVERSE_SPEED    (TB3CCR3)   // TB3.3 -> P6.2
#define RIGHT_REVERSE_SPEED   (TB3CCR4)   // TB3.4 -> P6.3
#define LCD_BACKLITE_DIMING   (TB3CCR5)   // TB3.5 -> P6.4

// --- Period & duty presets ----------
#define WHEEL_PERIOD   (50005)   // could change
#define WHEEL_OFF      (0)
#define SLOW           (35000u)
#define FAST           (50000u)
#define PERCENT_100    (50000u)
#define PERCENT_80     (40000u)


#define CMD_PIN        "9401"    // your 4-digit pin; change if needed
#define CMD_PIN_LEN    (4u)
#define IOT_PIN        CMD_PIN
#define IOT_PIN_LEN    CMD_PIN_LEN




#define BEGINNING 	   (0)


