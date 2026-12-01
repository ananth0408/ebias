#define RCC_CTLR0 (*(volatile unsigned int *)0x40021000)
#define RCC_CFGR0 (*(volatile unsigned int *)0x40021004)
#define RCC_APB2PCENR (*(volatile unsigned int *)0x40021018)
#define TIM1_CTLR (*(volatile unsigned int *)0x40012C00)
#define TIM1_ATRLR (*(volatile unsigned int *)((0x40012C00) + (0x2C)))
#define TIM1_PSC (*(volatile unsigned int *)((0x40012C00) + (0x28)))
#define TIM1_CNT (*(volatile unsigned int *)((0x40012C00) + (0x24)))
#define TIM1_INTFR (*(volatile unsigned int *)((0x40012C00) + (0x10)))
#define TIM1_SWEVGR (*(volatile unsigned int *)(0x40012C14))

void clock_init()
{
    // switching on HSE
    RCC_CTLR0 |= (1 << 16); // hse on
    while (!(RCC_CTLR0 & (1 << 17)))
        ; // waiting for hserdy

    RCC_APB2PCENR |= (0x1 << 11);
    TIM1_PSC = 7199;
    TIM1_ATRLR = 9999;
    TIM1_SWEVGR |= (1 << 0);

    // configuring the prescalers
    RCC_CFGR0 &= ~(0xF << 18);
    RCC_CFGR0 |= (1 << 10); // ppre1 /2 prescaler
    RCC_CFGR0 |= (1 << 16); // PLL source HSE
    RCC_CFGR0 |= (7 << 18); // PLLMUL = 9 (72MHz)
    RCC_CTLR0 |= (1 << 24); // PLL ON
    while (!(RCC_CTLR0 & (1 << 25)))
        ; // waiting for config

    // switching sysclk to pll
    RCC_CFGR0 &= ~(0x3);
    RCC_CFGR0 |= (1 << 1);
    while (((RCC_CFGR0 >> 2) & 0x3) != 0x2)
        ;
}
void delay()
{
    TIM1_INTFR &= ~(0x1);    // clear interrupt reg
    TIM1_CNT = 0;            // counter = 0 to ensure it counts fully
    TIM1_CTLR |= (0x1 << 0); // enable counter
    TIM1_CTLR |= (0x1 << 7); // enable auto reload register
    while (!(TIM1_INTFR & 0x1))
        ;
    TIM1_INTFR &= ~(0x1);
    TIM1_CTLR &= ~(0x1);
}