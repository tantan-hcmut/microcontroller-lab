/*
 * scheduler.h
 *
 *  Created on: Nov 13, 2025
 *      Author: HP-PC
 */

#ifndef INC_SCHEDULER_H_
#define INC_SCHEDULER_H_

#include "main.h"
#include <stdint.h>
#include <stdlib.h>

#define SCH_MAX_TASKS 40
#define SCH_NO_TASK_ID 0

typedef struct S_Task {
    uint32_t Delay;
    uint32_t Period;
    void (*pTask)(void);
    struct S_Task *next;
    uint32_t TaskID;
} S_Task;

typedef struct Container {
    uint8_t emptySlot;
    uint8_t numTask;
    S_Task *tail;
    uint32_t nextTaskID;
} Container;

void SCH_Init(void);
uint32_t SCH_Add_Task(void (*pFunction)(void), uint32_t DELAY, uint32_t PERIOD);
uint8_t SCH_Delete_Task(uint32_t taskID);
void SCH_Update(void);
void SCH_Dispatch_Tasks(void);
void SCH_Go_To_Sleep(void);
uint32_t SCH_Get_Time(void);

#endif /* INC_SCHEDULER_H_ */
