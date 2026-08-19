#ifndef SERIAL_H_
#define SERIAL_H_

#include <stdint.h>

// Public ring definitions
#define IOT_RING_RX_SZ  (16)
#define SMALL_RING_SIZE  (16)

extern volatile char IOT_Ring_Rx[IOT_RING_RX_SZ];
extern volatile unsigned int iot_rx_wr;
extern volatile unsigned int iot_rx_rd;

extern volatile unsigned char IOT_2_PC[SMALL_RING_SIZE];
extern volatile unsigned char PC_2_IOT[SMALL_RING_SIZE];

extern volatile unsigned int usb_rx_wr;
extern unsigned int usb_rx_rd;
extern unsigned int direct_iot;
extern unsigned int direct_usb;


extern char process_buffer[25];
extern char pb_index;

void Init_Serial_UCA0(char speed);
void Init_Serial_UCA1(void);
void USCI_A0_transmit(void);
void PC_send_string(char *s);
void PC_send_char(char c);
void IOT_send_string(const char *s);

void IOT_Transmit_String(const char *s);
void IOT_Request_SSID(void);
void IOT_Request_IP(void);
void Start_Capture_SSID(void);
void Start_Capture_IP(void);
void Parse_SSID(void);
void Parse_IP(void);
void Process_TCP_Command(void);
void IOT_Ping_Keepalive(void);


void IOT_Start_TCP_Server(void);



extern volatile unsigned char tcp_message_ready;
extern char ipd_buffer[64];




extern volatile char pc_ready;


#endif
