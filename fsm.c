/*
 * fsm.c
 *
 *  Created on: Nov 24, 2025
 *      Author: HP-PC
 */

#include "fsm.h"
#include <string.h>
#include <stdio.h>
#include "software_timer.h"

void command_parser_fsm(void) {
    // Lấy ký tự mới nhất trong buffer
    uint8_t last_index;
    uint8_t bufferCheck;

    if (index_buffer == 0) {
        last_index = MAX_BUFFER_SIZE - 1;
    } else {
        last_index = index_buffer - 1;
    }

    bufferCheck = buffer[last_index];

    switch (commandParserState) {
        case IDLE:
            if (bufferCheck == '!') {
                commandParserState = START_PROCESS;
            }
            break;

        case START_PROCESS:
            if (bufferCheck == 'R') {
                commandParserState = RECEIVE_R;
            } else if (bufferCheck == 'O') {
                commandParserState = RECEIVE_O;
            } else {
                commandParserState = IDLE;
            }
            break;

        case RECEIVE_R:
            if (bufferCheck == 'S') {
                commandParserState = RECEIVE_S;
            } else {
                commandParserState = IDLE;
            }
            break;

        case RECEIVE_S:
            if (bufferCheck == 'T') {
                commandParserState = RECEIVE_T;
            } else {
                commandParserState = IDLE;
            }
            break;

        case RECEIVE_T:
            if (bufferCheck == '#') {
                // Đã nhận đủ lệnh !RST#
                ADC_value = HAL_ADC_GetValue(&hadc1);

                extern char str_buffer[];
                sprintf(str_buffer, "!ADC=%lu#\r\n", ADC_value);

                start_send_data = 1;   // báo cho uart_communication_fsm bắt đầu gửi
                stop_send_data = 0;

                commandParserState = IDLE;
            } else {
                commandParserState = IDLE;
            }
            break;

        case RECEIVE_O:
            if (bufferCheck == 'K') {
                commandParserState = RECEIVE_K;
            } else {
                commandParserState = IDLE;
            }
            break;

        case RECEIVE_K:
            if (bufferCheck == '#') {
                // Đã nhận đủ lệnh !OK#
                start_send_data = 0;
                stop_send_data  = 1;   // báo cho uart_communication_fsm dừng
                commandParserState = IDLE;
            } else {
                commandParserState = IDLE;
            }
            break;

        default:
            commandParserState = IDLE;
            break;
    }
}

void uart_communication_fsm(void) {
    extern char str_buffer[];

    switch (uartCommunicationState) {

    case WAITING:
        if (start_send_data) {
            HAL_UART_Transmit(&huart2, (uint8_t *)"\r\n", 2, 100);
            HAL_UART_Transmit(&huart2, (uint8_t *)str_buffer, strlen(str_buffer), 100);

            // Setup timeout counter
            timeout_counter = TIMEOUT_TICKS;
            set_timer_1(10);
            set_timer_2(TIMEOUT_VALUE);

            uartCommunicationState = START_SEND_DATA;
        }

        if (stop_send_data) {
            uartCommunicationState = COMMUNICATE_ERROR;
        }
        break;


    case START_SEND_DATA:
        // Timeout 3s → resend
        if (timer2_flag) {
            HAL_UART_Transmit(&huart2, (uint8_t *)str_buffer, strlen(str_buffer), 100);
            set_timer_2(TIMEOUT_VALUE);
        }

        // Nếu có dữ liệu mới đến → reset timeout counter
        if (buffer_flag) {
            uartCommunicationState = TIME_OUT_STATE;
            set_timer_1(10);
        }

        // Nhận !OK#
        if (stop_send_data) {
            uartCommunicationState = STOP_SEND_DATA;
        }
        break;


    case TIME_OUT_STATE:
        // Đếm timeout bằng timer1
        if (timer1_flag) {
            timeout_counter--;
            set_timer_1(10);
        }

        // Hết timeout → gửi lại
        if (timeout_counter <= 0) {
            timeout_counter = TIMEOUT_TICKS;
            uartCommunicationState = START_SEND_DATA;
        }

        // Nếu nhận !OK# thì dừng
        if (stop_send_data) {
            uartCommunicationState = STOP_SEND_DATA;
        }
        break;


    case STOP_SEND_DATA:
        HAL_UART_Transmit(&huart2, (uint8_t *)"\r\nSTOP\r\n", 8, 100);

        start_send_data = 0;
        stop_send_data  = 0;
        buffer_flag = 0;

        uartCommunicationState = WAITING;
        break;


    case COMMUNICATE_ERROR:
        HAL_UART_Transmit(&huart2, (uint8_t *)"\r\nCOMMUNICATE ERROR\r\n", 21, 100);

        stop_send_data = 0;
        uartCommunicationState = WAITING;
        break;


    default:
        uartCommunicationState = WAITING;
        break;
    }
}
