/*
 * scheduler.c
 *
 *  Created on: Oct 30, 2025
 *      Author: TRONG
 */

#include "scheduler.h"
#include "main.h"

static sTask SCH_tasks_G[SCH_MAX_TASKS];
static uint32_t current_task_id = 0;

// danh sách liên kết với delay tương đối
static sTask *head = NULL;

void SCH_Init(void) {
    head = NULL;
    current_task_id = 0;

    for (int i = 0; i < SCH_MAX_TASKS; i++) {
        SCH_tasks_G[i].pTask = NULL;
        SCH_tasks_G[i].Delay = 0;
        SCH_tasks_G[i].Period = 0;
        SCH_tasks_G[i].RunMe = 0;
        SCH_tasks_G[i].TaskID = 0;
        SCH_tasks_G[i].next = NULL;
    }
}

uint32_t SCH_Add_Task(void (*pFunction)(), uint32_t DELAY, uint32_t PERIOD) {
    // 1. Tìm slot trống
    uint8_t Index = 0;
    while ((SCH_tasks_G[Index].pTask != NULL) && (Index < SCH_MAX_TASKS)) {
        Index++;
    }

    if (Index == SCH_MAX_TASKS) {
        return SCH_MAX_TASKS; // Mảng đầy
    }

    // 2. Khởi tạo task mới
    sTask* newTask = &SCH_tasks_G[Index];
    newTask->pTask = pFunction;
    newTask->Period = PERIOD;
    newTask->Delay = DELAY;
    newTask->RunMe = 0;
    newTask->TaskID = ++current_task_id;
    newTask->next = NULL;

    // 3. Chèn vào với delay tương đối
    if (head == NULL || DELAY < head->Delay) {
        // Chèn vào đầu
        if (head != NULL) {
            head->Delay -= DELAY; // Giảm delay của node cũ
        }
        newTask->next = head;
        head = newTask;
    } else {
        // Tìm vị trí chèn
        sTask* current = head;
        uint32_t accumulated_delay = current->Delay;

        while (current->next != NULL &&
               (accumulated_delay + current->next->Delay) <= DELAY) {
            accumulated_delay += current->next->Delay;
            current = current->next;
        }

        // Chèn sau current
        newTask->Delay = DELAY - accumulated_delay;
        newTask->next = current->next;

        if (current->next != NULL) {
            current->next->Delay -= newTask->Delay;
        }

        current->next = newTask;
    }

    return current_task_id;
}

uint8_t SCH_Delete_Task(uint32_t taskID) {
    if (head == NULL) return 0;

    sTask* prev = NULL;
    sTask* current = head;

    while (current != NULL) {
        if (current->TaskID == taskID) {
            // Tìm thấy task cần xóa
            if (prev == NULL) {
                // Xóa node đầu
                head = current->next;
                if (head != NULL) {
                    head->Delay += current->Delay; // Cộng delay vào node kế
                }
            } else {
                // Xóa node giữa/cuối
                prev->next = current->next;
                if (current->next != NULL) {
                    current->next->Delay += current->Delay;
                }
            }

            // Giải phóng node
            current->pTask = NULL;
            current->TaskID = 0;
            current->next = NULL;
            return 1;
        }
        prev = current;
        current = current->next;
    }

    return 0; // Không tìm thấy
}

void SCH_Update(void) {
    // O(1) - Chỉ giảm delay của task đầu tiên
    if (head != NULL) {
        if (head->Delay > 0) {
            head->Delay--;
        } else {
            // Task đầu tiên đã đến thời điểm chạy
            head->RunMe = 1;
        }
    }
}

void SCH_Dispatch_Tasks(void) {
    sTask* current = head;
    sTask* prev = NULL;

    while (current != NULL) {
        if (current->RunMe == 1) {
            // Thực thi task
            (*current->pTask)();
            current->RunMe = 0;

            if (current->Period > 0) {
                // Task định kỳ - xóa và thêm lại
                sTask* taskToReinsert = current;
                uint32_t period = current->Period;

                // Xóa khỏi vị trí hiện tại
                if (prev == NULL) {
                    head = current->next;
                    if (head != NULL) {
                        head->Delay += current->Delay;
                    }
                    current = head;
                } else {
                    prev->next = current->next;
                    if (current->next != NULL) {
                        current->next->Delay += current->Delay;
                    }
                    current = current->next;
                }

                // Thêm lại với period
                taskToReinsert->Delay = period;
                taskToReinsert->next = NULL;

                // Chèn lại
                if (head == NULL || period < head->Delay) {
                    if (head != NULL) {
                        head->Delay -= period;
                    }
                    taskToReinsert->next = head;
                    head = taskToReinsert;
                } else {
                    sTask* temp = head;
                    uint32_t acc = temp->Delay;

                    while (temp->next != NULL &&
                           (acc + temp->next->Delay) <= period) {
                        acc += temp->next->Delay;
                        temp = temp->next;
                    }

                    taskToReinsert->Delay = period - acc;
                    taskToReinsert->next = temp->next;

                    if (temp->next != NULL) {
                        temp->next->Delay -= taskToReinsert->Delay;
                    }

                    temp->next = taskToReinsert;
                }

                continue; // Không tăng prev vì đã xóa current
            } else {
                // Task một lần - xóa hoàn toàn
                if (prev == NULL) {
                    head = current->next;
                    if (head != NULL) {
                        head->Delay += current->Delay;
                    }
                    current->pTask = NULL;
                    current->TaskID = 0;
                    current = head;
                } else {
                    prev->next = current->next;
                    if (current->next != NULL) {
                        current->next->Delay += current->Delay;
                    }
                    current->pTask = NULL;
                    current->TaskID = 0;
                    current = current->next;
                }
                continue;
            }
        }

        prev = current;
        current = current->next;
    }
}

void SCH_Go_To_Sleep(void) {
    __WFI();
}
