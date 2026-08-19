#ifndef WHEELS_H_
#define WHEELS_H_

void Wheels_Request_Forward(unsigned int left_duty, unsigned int right_duty);
void Wheels_Request_Reverse(unsigned int left_duty, unsigned int right_duty);
void Wheels_Request_Stop(void);


// ===== Project 7 / Lecture 11 State Machine =====
typedef enum {
  IDLE,
  Configure_Wheel_Speeds,
  Forward_Move_Start,
  Forward_Adjust,
  Reverse_Move_Start,
  Reverse_Adjust,
  Initiate_Stop,
  Stop
} WHEELS_STATE_T;

extern volatile WHEELS_STATE_T requested_move;

// Requests/flags to build out logic step-by-step
extern volatile unsigned char forward_request;
extern volatile unsigned char reverse_request;

// 10 ms–based dead-time timer
extern unsigned int wheels_stop_timer;

// API
void Wheels_Process(void);

void Wheels_Request_Forward(unsigned int left_duty, unsigned int right_duty);
void Wheels_Request_Pivot(unsigned int left_forward, unsigned int right_reverse);
void Wheels_Request_Reverse(unsigned int left_duty, unsigned int right_duty);
void Wheels_Request_Stop(void);
void Wheels_Enable_LineFollow(unsigned char enable);

void all_wheels_off(void);
void wheels_off(void);

#endif
