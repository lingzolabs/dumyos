// main.c
#include "dumyos/os.h"
#include "stm32f1xx.h"
#include <stddef.h>
#include <stdint.h>

void SystemClock_Config(void);

void task1(void *p) {
  while (1) {
    // LED1 toggle
    GPIOA->BSRR = GPIO_BSRR_BS1;
    OS_Delay(1000);
    GPIOA->BSRR = GPIO_BSRR_BR1;
    OS_Delay(1000);
  }
}

void task2(void *p) {
  while (1) {
    // LED2 toggle
    GPIOA->BSRR = GPIO_BSRR_BS3;
    OS_Delay(100);
    GPIOA->BSRR = GPIO_BSRR_BR3;
    OS_Delay(100);
  }
}

void gpio_init() {
  GPIOA->CRL &=
      ~((GPIO_CRL_MODE1 | GPIO_CRL_CNF1) | (GPIO_CRL_MODE2 | GPIO_CRL_CNF2) |
        (GPIO_CRL_MODE3 | GPIO_CRL_CNF3));

  // 设置MODE=0b11 (50MHz)，CNF=0b00 (推挽输出)
  GPIOA->CRL |= ((GPIO_CRL_MODE1_1 | GPIO_CRL_MODE1_0) |
                 (GPIO_CRL_MODE2_1 | GPIO_CRL_MODE2_0) |
                 (GPIO_CRL_MODE3_1 | GPIO_CRL_MODE3_0));

  // 初始输出低电平，使用BSRR复位对应位
  GPIOA->BSRR = GPIO_BSRR_BR1 | GPIO_BSRR_BR2 | GPIO_BSRR_BR3;
}
static uint32_t stack[128];
static uint32_t stack2[128];
int main(void) {
  SystemClock_Config();
  gpio_init();
  OS_Init();
  OS_CreateTask(task1, NULL, 4, stack, 128);
  OS_CreateTask(task2, NULL, 2, stack2, 128);
  OS_Start();
}

void SystemClock_Config(void) {
  /* 1. 使能外部高速晶振 HSE */
  RCC->CR |= RCC_CR_HSEON;
  while ((RCC->CR & RCC_CR_HSERDY) == 0)
    ; // 等待 HSE 就绪

  /* 2. 配置 Flash 预取缓冲区和等待状态 */
  FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

  /* 3. 配置 AHB、APB1、APB2 时钟预分频 */
  RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
  RCC->CFGR |= RCC_CFGR_HPRE_DIV1;  // AHB = SYSCLK / 1 = 72 MHz
  RCC->CFGR |= RCC_CFGR_PPRE1_DIV2; // APB1 = 36 MHz (最大36 MHz)
  RCC->CFGR |= RCC_CFGR_PPRE2_DIV1; // APB2 = 72 MHz

  /* 4. 配置 PLL：PLLCLK = HSE * 9 = 8 MHz * 9 = 72 MHz */
  RCC->CFGR &= ~RCC_CFGR_PLLMULL; // 清除 PLL 倍频因子位
  RCC->CFGR |= RCC_CFGR_PLLMULL9; // PLL 乘以9
  RCC->CFGR |= RCC_CFGR_PLLSRC;   // PLL 入口选择 HSE

  /* 5. 使能 PLL */
  RCC->CR |= RCC_CR_PLLON;
  while ((RCC->CR & RCC_CR_PLLRDY) == 0)
    ;                                 // 等待 PLL 就绪
  RCC->APB2ENR |= RCC_APB2ENR_IOPAEN; // 使能 GPIOA 时钟

  /* 6. 选择 PLL 作为系统时钟 */
  RCC->CFGR &= ~RCC_CFGR_SW;    // 清除 SW 选择位
  RCC->CFGR |= RCC_CFGR_SW_PLL; // 选择 PLL 作为系统时钟
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL)
    ; // 等待切换完成
}
