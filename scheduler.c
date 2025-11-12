/*
 * scheduler.c
 *
 *  Created on: 13 thg 11, 2025
 *      Author: HP-PC
 */

#include "scheduler.h"

static volatile uint32_t g_ticks10ms = 0;

static inline void SCH_EnterCritical(void){ __disable_irq(); }
static inline void SCH_ExitCritical(void){ __enable_irq(); }

static Container *container = NULL;

static S_Task* addNode(void (*pFunction)(void), uint32_t delay, uint32_t period, uint32_t id) {
    S_Task* newNode = (S_Task*)malloc(sizeof(S_Task));
    if (!newNode) return NULL;
    newNode->Delay = delay;
    newNode->Period = period;
    newNode->pTask = pFunction;
    newNode->next = NULL;
    newNode->TaskID = id;
    return newNode;
}

void SCH_Init(void) {
    container = (Container*)malloc(sizeof(Container));
    container->tail = NULL;
    container->numTask = 0;
    container->emptySlot = 0;
    container->nextTaskID = 1;
}


uint32_t SCH_Add_Task(void (*pFunction)(void), uint32_t DELAY, uint32_t PERIOD) {
    if (!container) return SCH_NO_TASK_ID;
    if (container->numTask >= SCH_MAX_TASKS) return SCH_NO_TASK_ID;

    uint32_t id = container->nextTaskID++;
    S_Task *newNode = addNode(pFunction, DELAY, PERIOD, id);
    if (!newNode) return SCH_NO_TASK_ID;

    SCH_EnterCritical();

    if (container->tail == NULL) {
        container->tail = newNode;
        newNode->next = newNode;
        container->numTask++;
        SCH_ExitCritical();
        return id;
    }

    S_Task *temp = container->tail->next; // head
    S_Task *prev = container->tail;
    uint32_t total = 0;

    for (uint8_t i = 0; i < container->numTask; i++) {
        total += temp->Delay;
        if (total > DELAY) {
            newNode->Delay = DELAY - (total - temp->Delay);
            temp->Delay -= newNode->Delay;
            newNode->next = temp;
            prev->next = newNode;
            container->numTask++;
            SCH_ExitCritical();
            return id;
        }
        prev = temp;
        temp = temp->next;
    }

    // chèn cuối vòng
    newNode->Delay = DELAY - total;
    newNode->next = container->tail->next;
    container->tail->next = newNode;
    container->tail = newNode;
    container->numTask++;

    SCH_ExitCritical();
    return id;
}

uint8_t SCH_Delete_Task(uint32_t taskID) {
    if (!container || !container->tail) return 0;

    SCH_EnterCritical();

    S_Task *curr = container->tail->next; // head
    S_Task *prev = container->tail;

    for (uint8_t i = 0; i < container->numTask; i++) {
        if (curr->TaskID == taskID) {
            // giữ bất biến delta: dồn delay của curr cho node kế tiếp
            if (curr->next) {
                curr->next->Delay += curr->Delay; // head->Delay=0 thì không ảnh hưởng
            }

            if (container->numTask == 1) {
                // xóa node duy nhất
                container->tail = NULL;
            } else {
                // nối bỏ curr ra khỏi vòng
                prev->next = curr->next;
                if (curr == container->tail) {
                    container->tail = prev; // cập nhật tail nếu xóa tail
                }
            }

            free(curr);
            container->numTask--;

            SCH_ExitCritical();
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }

    SCH_ExitCritical();
    return 0;
}

void SCH_Update(void) {
    if (container && container->tail) {
        g_ticks10ms++;
        if (container->tail->next->Delay > 0) {
            container->tail->next->Delay--;
        }
    }
}

void SCH_Dispatch_Tasks(void) {
    if (!container || !container->tail) return;

    // xử lý mọi task có Delay==0
    while (container->tail && container->tail->next->Delay == 0) {
        S_Task *head = container->tail->next;
        void (*func)(void) = head->pTask;
        uint32_t period = head->Period;
        uint32_t id = head->TaskID;

        // xóa ra khỏi danh sách trước khi chạy để giảm thời gian giữ critical
        SCH_Delete_Task(id);

        if (func) { func(); }

        if (period > 0) {
            (void)SCH_Add_Task(func, period, period);
        }
    }

    SCH_Go_To_Sleep();
}

void SCH_Go_To_Sleep(void) {
    HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI);
}

uint32_t SCH_Get_Time(void) {
    return g_ticks10ms;
}

