#define PRESSED			(0x00)
#define NOT_OKAY 		(0x00)
#define DEBOUNCE_RESTART	(0x00)
#define DEBOUNCE_TIME		(10000)
#define OKAY				(0x01)
#define RELEASED			(0x01)

// switch state globals (defined in switches.c)
extern char sw1_position;
extern char sw2_position;

// the debounce driver entry point (defined in switches.c)
void Switches_Process(void);

