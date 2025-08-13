#include "os.h"
#include <stddef.h>
#include <stdint.h>
#include <stm32f1xx.h>
#include <string.h>

volatile os_task_t tasks[OS_MAX_TASKS];
volatile int32_t task_count = 1;
volatile int32_t current_task = -1;
volatile int32_t next_task = -1;

volatile int32_t prio_head[OS_MAX_PRIO];
volatile uint32_t ready_bitmap = 0;
// use for idle task
static uint32_t idle_stack[32];

static inline void set_ready(int prio, int tid) {
  tasks[tid].next = prio_head[prio];
  prio_head[prio] = tid;
  ready_bitmap |= (1u << prio);
  tasks[tid].state = TASK_STATE_READY;
}

static inline int32_t pop_ready(int prio) {
  int32_t tid = prio_head[prio];
  if (tid >= 0) {
    prio_head[prio] = tasks[tid].next;
    tasks[tid].next = -1;
    if (prio_head[prio] == -1)
      ready_bitmap &= ~(1u << prio);
  }
  return tid;
}
static inline int highest_ready_prio(void) {
  if (ready_bitmap == 0)
    return -1;
  return __builtin_ctz(ready_bitmap);
}
static inline int32_t pick_next_task(void) {
  int prio = highest_ready_prio();
  if (prio < 0)
    return -1;
  return pop_ready(prio);
}

static void init_task_stack(os_task_t *t, void (*task)(void *), void *param) {
  uint32_t *sp = t->stack_base + t->stack_size; // top
  // sp = (uint32_t *)((uint32_t)sp & 0xFFFFFFF8); // Ensure 8-byte alignment
  // hardware stacked registers
  *(--sp) = 0x01000000UL;    // xPSR
  *(--sp) = (uint32_t)task;  // PC with Thumb bit set
  *(--sp) = 0xFFFFFFFD;      // LR (task should not return)
  *(--sp) = 0x12121212;      // R12
  *(--sp) = 0x03030303;      // R3
  *(--sp) = 0x02020202;      // R2
  *(--sp) = 0x01010101;      // R1
  *(--sp) = (uint32_t)param; // R0

  // reserve space for R4-R11 (software saved)
  *(--sp) = 0x11111111; // R11
  *(--sp) = 0x10101010; // R10
  *(--sp) = 0x09090909; // R9
  *(--sp) = 0x08080808; // R8
  *(--sp) = 0x07070707; // R7
  *(--sp) = 0x06060606; // R6
  *(--sp) = 0x05050505; // R5
  *(--sp) = 0x04040404; // R4

  t->sp = sp;
}

void OS_Init(void) {
  SysTick_Config(SystemCoreClock / 1000);
  memset((void *)tasks, 0x00, sizeof(tasks));
  for (int i = 0; i < OS_MAX_TASKS; i++) {
    tasks[i].state = TASK_STATE_UNUSED;
    tasks[i].next = -1;
  }
  for (int i = 0; i < OS_MAX_PRIO; i++)
    prio_head[i] = -1;
  ready_bitmap = 0;
  task_count = 1;
  current_task = -1;
  next_task = -1;
  NVIC_SetPriority(PendSV_IRQn, (1UL << __NVIC_PRIO_BITS) - 1);
  NVIC_SetPriority(SysTick_IRQn, (1UL << __NVIC_PRIO_BITS) - 2);
}

int OS_CreateTask(void (*task)(void *), void *param, uint8_t priority,
                  uint32_t *stack_mem, uint32_t stack_size_words) {
  if (task_count >= OS_MAX_TASKS)
    return -1;
  if (priority >= OS_MAX_PRIO)
    return -1;
  int32_t tid = task_count++;
  tasks[tid].stack_base = stack_mem;
  tasks[tid].stack_size = stack_size_words;
  tasks[tid].priority = priority;
  tasks[tid].delay_ticks = 0;
  tasks[tid].next = -1;
  tasks[tid].state = TASK_STATE_READY;
  init_task_stack((os_task_t *)&tasks[tid], task, param);
  __disable_irq();
  set_ready(priority, tid);
  __enable_irq();
  return tid;
}

static void IdleTask(void *param) {
  while (1) {
    __WFI();
  }
}

void OS_SetIdelTask() {
  int32_t tid = 0;
  tasks[tid].stack_base = idle_stack;
  tasks[tid].stack_size = sizeof(idle_stack) / sizeof(uint32_t);
  tasks[tid].priority = OS_MAX_PRIO - 1;
  tasks[tid].delay_ticks = 0;
  tasks[tid].next = -1;
  tasks[tid].state = TASK_STATE_READY;
  init_task_stack((os_task_t *)&tasks[tid], IdleTask, NULL);
  __disable_irq();
  set_ready(OS_MAX_PRIO - 1, tid);
  __enable_irq();
}

void OS_Start(void) {
  OS_SetIdelTask();
  current_task = -1;
  SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
  while (1) { // can't be here
  }
}

void OS_Yield(void) {
  __disable_irq();
  if (current_task >= 0) {
    set_ready(tasks[current_task].priority, current_task);
  }
  next_task = pick_next_task();
  if (next_task < 0) { // 没有合适任务切换到空闲任务
    next_task = 0;
  }
  SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk;
  __enable_irq();
}

void OS_TickHandler(void) {
  __disable_irq();
  for (int i = 1; i < task_count; i++) {
    if (tasks[i].state == TASK_STATE_SLEEPING && tasks[i].delay_ticks > 0) {
      tasks[i].delay_ticks--;
      if (tasks[i].delay_ticks == 0) {
        set_ready(tasks[i].priority, i);
      }
    } else if (tasks[i].state != TASK_STATE_RUNNING) {
      set_ready(tasks[i].priority, i);
    }
  }
  next_task = pick_next_task();
  if (next_task != current_task && next_task >= 0) { // 没有合适任务不切换
    SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk;
  }
  __enable_irq();
}

void OS_Delay(uint32_t ticks) {
  __disable_irq();
  if (current_task >= 0) {
    tasks[current_task].delay_ticks = ticks;
    tasks[current_task].state = TASK_STATE_SLEEPING;
    next_task = pick_next_task();
    if (next_task < 0) { // 没有合适任务切换到空闲任务
      next_task = 0;
    }
  }
  SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk;
  __enable_irq();
}

void SysTick_Handler(void) { OS_TickHandler(); }

void *OS_SwitchTask(void) {
  tasks[current_task].state = TASK_STATE_SLEEPING;
  tasks[next_task].state = TASK_STATE_RUNNING;
  current_task = next_task;
  next_task = -1;
  return tasks[current_task].sp;
}
