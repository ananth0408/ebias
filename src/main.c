#include "driver.h"
// for a 72MHz clock
#define ADC1_CTLR2 (*(volatile unsigned int *)0x40012408)
#define ADC1_SAMPTR2 (*(volatile unsigned int *)0x40012410)
#define GPIOB_OUTDR (*(volatile unsigned int *)0x40010C0C)
#define GPIOB_INDR (*(volatile unsigned int *)0x40010C08)
#define ADC1_RDATAR (*(volatile unsigned int *)0x4001244C)
#define ADC1_RSQR1 (*(volatile unsigned int *)0x4001242C)
#define ADC1_RSQR3 (*(volatile unsigned int *)0x40012434)
#define GPIOA_BSHR (*(volatile unsigned int *)0x40010810)
#define GPIOB_CFGLR (*(volatile unsigned int *)0x40010C00)
#define ADC1_STATR (*(volatile unsigned int *)0x40012400)

// pa4 is backward, pa5 is forward
unsigned int pa4, pa5;
volatile unsigned int adc_voltage, adc_mapped;
volatile int travel;

void ADC_init()
{
    RCC_CFGR0 &= ~(0x3 << 14);
    RCC_CFGR0 |= (0x2 << 14);                        // psc so that adcclk = 12MHz
    RCC_APB2PCENR |= (1 << 2) | (1 << 9) | (1 << 3); // enabling adcclk
    GPIOA_CFGLR &= ~(0xF << 8);                      // clearing bits 8 through 11 to initalise pa2 as analog input mode
    // configure channel 2
    ADC1_RSQR1 &= ~(0XF << 20);
    ADC1_RSQR3 &= ~(0x1F << 0);
    ADC1_SAMPTR2 |= (0x7 << 6); // set long sampling time due to high impedence of the hall effect sensor
    ADC1_CTLR2 |= (1 << 0);     // adon
    ADC1_CTLR2 |= (1 << 1);     // starts adc conversion and enables ccm
    for (volatile int i = 0; i < 10; i++)
    {
        __asm__("nop"); // one loop cycle is 4 cpu cycles. we need to wait at least 2 adc cycles(12 cpu cycles).
    }; // wait for 0
    ADC1_CTLR2 |= (1 << 3); // rstcal
    while ((ADC1_CTLR2 & (1 << 3)))
        ;                   // wait for 0
    ADC1_CTLR2 |= (1 << 2); // cal
    while ((ADC1_CTLR2 & (1 << 2)))
        ;
    // enable software trigger
    ADC1_CTLR2 |= (1 << 20);
    ADC1_CTLR2 |= (0x7 << 17);
    ADC1_RSQR3 |= (2 << 0);
    ADC1_CTLR2 |= (1 << 22); // starts conversion
    while (!(ADC1_STATR & (1 << 1)))
        ;
    adc_voltage = ADC1_RDATAR & 0xFFF;
}

void main()
{
    clock_init();
    ADC_init();
    PWM_init();
    brakeState(); // initialising pins for reading button state
    GPIOA_CFGLR &= ~(0xFF0000);
    GPIOA_CFGLR &= ~(0xF << 24);
    GPIOA_CFGLR |= (0x2 << 24); // pin 6 HIGH
    GPIOA_BSHR = (1 << 6);
    GPIOB_CFGLR |= (0x88 << 00);
    GPIOB_OUTDR |= (0x3 << 0);

    // deciding how to rotate shaft
    while (1)
    {
        adc_voltage = (ADC1_RDATAR & (0xFFF));
        adc_mapped = adc_voltage;
        pa4 = (GPIOB_INDR >> 0) & (0x1);
        pa5 = (GPIOB_INDR >> 1) & (0X1);
        if ((pa4 & pa5) == 1)
        {
            brakeState();
        }
        else if (pa4 == 0)
        {
            adc_voltage = (ADC1_RDATAR & (0xFFF));
            if (adc_voltage >= 993) // 993
            {
                adc_mapped = 993;
                backward();
            }
            else
            {
                brakeState();
            }
        }
        else if (pa5 == 0)
        {
            adc_voltage = (ADC1_RDATAR & (0xFFF));
            if (adc_voltage <= 3103) // 3103
            {
                adc_mapped = 3103;
                forward();
            }
            else
            {
                brakeState();
            }
        }
        else
        {
            brakeState(); // if input is invalid
        }
        // calculating travel percentage
        travel = ((adc_voltage - 993) * 100) / (2110);
    }

    // testing
    // while (1)
    // {
    //     forward();
    //     delai();
    //     backward();
    //     delai();
    //     brakeState();
    //     delai();
    // }

    // testing again
    // while (1)
    // {
    //     TIM2_CH2CVR = 7200; // 0% -> LED MUST turn completely OFF
    //     delay();
    //     TIM2_CH2CVR = 7200 - DUTY; // 5% -> LED glows very dimly
    //     delay();
    // }
}
