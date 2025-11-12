/*
 * scheduler.h
 *
 *  Created on: Oct 25, 2025
 *      Author: TRONG
 */

#ifndef INC_SCHEDULER_H_
#define INC_SCHEDULER_H_

#include <stdint.h> // To use uint32_t, uint8_t

// define sTask
typedef struct sTaskNode{
    void (* pTask)(void);      // Con trỏ hàm
    uint32_t Delay;            // Thời gian delay (tính bằng tick)
    uint32_t Period;           // Chu kỳ lặp lại
    uint8_t RunMe;             // Cờ báo hiệu chạy
    uint32_t TaskID;           // ID của Task (dùng để xóa)
    struct sTaskNode *next;
} sTask;

#define SCH_MAX_TASKS 40

void SCH_Init(void);
uint32_t SCH_Add_Task(void (*pFunction)(), uint32_t DELAY, uint32_t PERIOD);
uint8_t SCH_Delete_Task(uint32_t taskID);
uint32_t SCH_Get_Tick(void);
extern uint32_t g_tick_count;
void SCH_Update(void);
void SCH_Dispatch_Tasks(void);
void SCH_Go_To_Sleep(void);
#endif /* INC_SCHEDULER_H_ */
