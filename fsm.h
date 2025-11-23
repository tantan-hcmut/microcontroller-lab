/*
 * fsm.h
 *
 *  Created on: Nov 24, 2025
 *      Author: HP-PC
 */

#ifndef INC_FSM_H_
#define INC_FSM_H_

#include "main.h"

#define IDLE 0
#define START_PROCESS 1
#define RECEIVE_O 2
#define RECEIVE_R 3
#define RECEIVE_S 4
#define RECEIVE_T 5
#define RECEIVE_K 6

#define COMMUNICATE_ERROR 10
#define WAITING 11
#define START_SEND_DATA 12
#define STOP_SEND_DATA 13
#define TIME_OUT_STATE 14

#define MAX_BUFFER_SIZE 30
#define TIMEOUT_VALUE 3000 // 3000ms = 3s
#define TIMEOUT_TICKS (TIMEOUT_VALUE / 10)

extern uint8_t buffer[MAX_BUFFER_SIZE];
extern uint8_t index_buffer;
extern uint8_t buffer_flag;

extern int commandParserState;
extern int uartCommunicationState;

extern uint32_t ADC_value;
extern uint8_t start_send_data;
extern uint8_t stop_send_data;
extern int timeout_counter;

extern UART_HandleTypeDef huart2;
extern ADC_HandleTypeDef hadc1;

void command_parser_fsm(void);
void uart_communication_fsm(void);

#endif /* INC_FSM_H_ */
