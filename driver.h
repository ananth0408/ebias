#define GPIOA_CFGLR (*(volatile unsigned int *)0x40010800)
#define TIM2_CTLR1 (*(volatile unsigned int *)0x40000000)
#define TIM2_CTLR2 (*(volatile unsigned int *)0x40000004)
#define TIM2_PSC (*(volatile unsigned int *)0x40000028)
#define TIM2_ATRLR (*(volatile unsigned int *)0x4000002C)
#define TIM2_CHCTLR1 (*(volatile unsigned int *)0x40000018)
#define TIM2_CCER (*(volatile unsigned int *)0x40000020)
#define TIM2_CH1CVR (*(volatile unsigned int *)0x40000034)
#define TIM2_CH2CVR (*(volatile unsigned int *)0x40000038)
#define TIM2_SWEVGR (*(volatile unsigned int *)0x40000014)
#define TIM2_CNT (*(volatile unsigned int *)0x40000024)
#define RCC_APB1PCENR (*(volatile unsigned int *)0x4002101C)

#include "clock.h"

#define DUTY ((7200UL * 7619UL) / 10000UL); // duty cycle is 76.19%, to convert 210 rpm to 160rpm
void PWM_init()
{
    // peripheral clocks and o/p setup
    RCC_APB2PCENR |= (1 << 0) | (1 << 2);
    RCC_APB1PCENR |= (1 << 0);
    GPIOA_CFGLR &= ~(0xFF);
    GPIOA_CFGLR |= (3 << 0) | (2 << 2) | (3 << 4) | (2 << 6);

    // pwm setup
    TIM2_PSC = 0;
    TIM2_ATRLR = 7199;

    TIM2_CHCTLR1 &= ~((3 << 0) | (3 << 8));
    TIM2_CHCTLR1 |= (1 << 3) | (0x6 << 4) | (1 << 11) | (0x6 << 12);

    // enabling output drivers
    TIM2_CCER |= (1 << 0) | (1 << 4);

    // initialise safe brakes
    TIM2_CH1CVR = 7200;
    TIM2_CH2CVR = 7200;

    // start the counter
    TIM2_SWEVGR |= (1 << 0);
    TIM2_CNT = 0;
    TIM2_CTLR1 |= (1 << 0);
}

void forward()
{
    // pwm drive
    TIM2_CH1CVR = 7200;
    TIM2_CH2CVR = 7200 - DUTY;
}

void backward()
{
    TIM2_CH1CVR = 7200 - DUTY;
    TIM2_CH2CVR = 7200;
}

void brakeState()
{
    TIM2_CH1CVR = 7200;
    TIM2_CH2CVR = 7200;
}