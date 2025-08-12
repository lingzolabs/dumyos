#pragma once
#include <stdint.h>

#define OS_MAX_TASKS 16
#define OS_MAX_PRIO 32 // 0..31, 0 = highest priority

typedef enum {
  TASK_STATE_READY = 0,
  TASK_STATE_RUNNING,
  TASK_STATE_SLEEPING,
  TASK_STATE_UNUSED
} task_state_t;

// Force task struct to be 32 bytes for simple assembly indexing
typedef struct {
  uint32_t *sp;         // 0
  uint32_t *stack_base; // 4
  uint32_t stack_size;  // 8
  uint8_t priority;     // 12
  uint8_t _pad[3];      // 13..15
  uint32_t state;       // 16 (task_state_t as uint32_t)
  uint32_t delay_ticks; // 20
  int32_t next;         // 24
  uint32_t _reserved;   // 28 -> total 32 bytes
} os_task_t;

void OS_Init(void);
int OS_CreateTask(void (*task)(void *), void *param, uint8_t priority,
                  uint32_t *stack_mem, uint32_t stack_size_words);
void OS_Start(void);
void OS_Delay(uint32_t ticks);
void OS_Yield(void);

// Switch to the next task and return its stack pointer
void *OS_SwitchTask(void);

// Symbols used by assembly PendSV handler
extern volatile os_task_t tasks[];
extern volatile int32_t current_task;
extern volatile int32_t next_task;
