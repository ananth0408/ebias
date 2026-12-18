
#include "driver.h"
#include "BSP/bsp.h"
#include "uart.h"
#include <stdint.h>
#include <stdio.h>

#define ADC1_CTLR2 (*(volatile uint32_t *)0x40012408)
#define ADC1_SAMPTR2 (*(volatile uint32_t *)0x40012410)

#define GPIOB_OUTDR (*(volatile uint32_t *)0x40010C0C)
#define GPIOB_INDR (*(volatile uint32_t *)0x40010C08)

#define ADC1_STATR (*(volatile uint32_t *)0x40012400)

//  CAN FIFO0 diagnostic access for the ISR
#define CAN_RFIFO0_REG (*(volatile uint32_t *)0x4000640C)
#define CAN_RFIFO0_FMP0 (3U << 0)

#define ADC1_RDATAR (*(volatile uint32_t *)0x4001244C)
#define ADC1_RSQR1 (*(volatile uint32_t *)0x4001242C)
#define ADC1_RSQR3 (*(volatile uint32_t *)0x40012434)

#define GPIOB_CFGLR (*(volatile uint32_t *)0x40010C00)
#define GPIOA_BSHR (*(volatile uint32_t *)0x40010810)

unsigned int pa4, pa5;

volatile unsigned int adc_voltage, adc_mapped;
volatile int travel;

static volatile int8_t can_tx_mailbox = -1;
static volatile int tx_request_result = -1;
static volatile int can_last_tx_status = 0;
/* =========================================================
   CAN DOUBLE BUFFER
   ========================================================= */

static volatile CAN_Frame_t tx_buffers[2];
static volatile uint8_t active_buffer = 0;

/* =========================================================
   ADC INITIALISATION
   ========================================================= */

void ADC_init(void)
{
    RCC_CFGR0 &= ~(0x3U << 14);
    RCC_CFGR0 |= (0x2U << 14);

    RCC_APB2PCENR |= (1U << 2) | (1U << 9) | (1U << 3);

    GPIOA_CFGLR &= ~(0xFU << 16);

    ADC1_RSQR1 &= ~(0xFU << 20);
    ADC1_RSQR3 &= ~(0x1FU << 0);

    ADC1_SAMPTR2 |= (0x7U << 12);

    ADC1_CTLR2 |= (1U << 0);
    ADC1_CTLR2 |= (1U << 1);

    for (volatile int i = 0; i < 10; i++)
        __asm__("nop");

    ADC1_CTLR2 |= (1U << 3);

    while (ADC1_CTLR2 & (1U << 3))
    {
    }

    ADC1_CTLR2 |= (1U << 2);

    while (ADC1_CTLR2 & (1U << 2))
    {
    }

    ADC1_CTLR2 |= (1U << 20);
    ADC1_CTLR2 |= (0x7U << 17);

    ADC1_RSQR3 |= (4U << 0);

    ADC1_CTLR2 |= (1U << 22);

    while (!(ADC1_STATR & (1U << 1)))
    {
    }

    adc_voltage = ADC1_RDATAR & 0xFFFU;
}

//    PREPARE E-BIAS CAN FRAME

//    ID  = 0x041
//    DLC = 3

//    Byte 0 = ADC position high byte
//    Byte 1 = ADC position low byte
//    Byte 2 = Actuator travel percentage

static void Prepare_CAN_Frame(void)
{
    uint16_t position = (uint16_t)(adc_voltage & 0x0FFFU);

    int pct = travel;

    if (pct < 0)
        pct = 0;

    if (pct > 100)
        pct = 100;

    uint8_t write_buffer = (uint8_t)(active_buffer ^ 1U);

    tx_buffers[write_buffer].id = CAN_EBIAS_ID;
    tx_buffers[write_buffer].dlc = 3U;

    /* Big-endian position */
    tx_buffers[write_buffer].data.bytes[0] =
        (uint8_t)(position >> 8);

    tx_buffers[write_buffer].data.bytes[1] =
        (uint8_t)(position & 0xFFU);

    tx_buffers[write_buffer].data.bytes[2] =
        (uint8_t)pct;

    /* Publish completed buffer */
    active_buffer = write_buffer;
}

int main(void)
{
    /* Existing 72 MHz clock */
    clock_init();

    uart_init();

    ADC_init();

    PWM_init();

    brakeState();

    /* CAN and timer initialisation */
    CAN_BSP_Init();

    printf("CAN INITIALISED\r\n");

    TIM3_Init();

    /* Existing motor/direction pin configuration */

    GPIOA_CFGLR &= ~(0xFF0000U);
    GPIOA_CFGLR &= ~(0xFU << 24);

    GPIOA_CFGLR |= (0x2U << 24);

    GPIOA_BSHR = (1U << 6);

    GPIOB_CFGLR |= (0x88U << 0);

    GPIOB_OUTDR |= (0x3U << 0);

    /* Initialise CAN buffers */
    for (uint8_t i = 0; i < 2U; i++)
    {
        tx_buffers[i].id = CAN_EBIAS_ID;
        tx_buffers[i].dlc = 3U;

        tx_buffers[i].data.words[0] = 0U;
        tx_buffers[i].data.words[1] = 0U;
    }

    printf("E-BIAS CAN READY\r\n");

    while (1)
    {
        /* -------------------------------------------------
           READ ADC
           ------------------------------------------------- */

        adc_voltage = ADC1_RDATAR & 0xFFFU;

        adc_mapped = adc_voltage;

        /* Read direction switches */

        pa4 = (GPIOB_INDR >> 0) & 1U;
        pa5 = (GPIOB_INDR >> 1) & 1U;

        /* Existing motor direction logic */

        if ((pa4 & pa5) == 1U)
        {
            brakeState();
        }
        else if (pa4 == 0U)
        {
            if (adc_voltage >= 993U)
            {
                adc_mapped = 993U;
                backward();
            }
            else
            {
                brakeState();
            }
        }
        else if (pa5 == 0U)
        {
            if (adc_voltage <= 3903U)
            {
                adc_mapped = 3903U;
                forward();
            }
            else
            {
                brakeState();
            }
        }
        else
        {
            brakeState();
        }

        /* -------------------------------------------------
           CALCULATE ACTUATOR TRAVEL PERCENTAGE
           ------------------------------------------------- */

        if (adc_voltage <= 993U)
        {
            travel = 0;
        }
        else if (adc_voltage >= 3903U)
        {
            travel = 100;
        }
        else
        {
            travel = (int)(((adc_voltage - 993U) * 100U) / 2910U);
        }

        /* -------------------------------------------------
           REFRESH CAN SNAPSHOT EVERY 1 ms
           ------------------------------------------------- */

        static uint32_t last_can_update = 0U;

        if ((uint32_t)(system_ms - last_can_update) >= 1U)
        {
            last_can_update = system_ms;

            Prepare_CAN_Frame();
        }
    }
}

/* =========================================================
   CAN RX0 INTERRUPT HANDLER

   STM32 sends standard ID 0x000.
   CH32 responds with standard ID 0x041.
   ========================================================= */

void USB_LP_CAN1_RX0_IRQHandler(void)
    __attribute__((interrupt));

void USB_LP_CAN1_RX0_IRQHandler(void)
{
    /*
       Drain all pending FIFO0 messages.

       This prevents messages from accumulating
       and keeping the FIFO0 interrupt pending.
    */

    while ((CAN_RFIFO0_REG & CAN_RFIFO0_FMP0) != 0U)
    {
        CAN_Frame_t rx_frame;

        CAN_Receive(&rx_frame, CAN_FIFO);

        /* Check synchronisation ID */

        if (rx_frame.id == CAN_SYNC_ID)
        {

            last_sync_time = system_ms;

            /* Prepare local transmission frame */

            CAN_Frame_t frame_to_send;

            frame_to_send.id =
                tx_buffers[active_buffer].id;

            frame_to_send.dlc =
                tx_buffers[active_buffer].dlc;

            for (uint8_t i = 0; i < 8U; i++)
            {
                frame_to_send.data.bytes[i] =
                    tx_buffers[active_buffer].data.bytes[i];
            }

            /* Request E-Bias transmission */

            if (can_tx_mailbox == -1)
            {
                int result = CAN_Transmit(&frame_to_send);

                tx_request_result = result;

                if (result >= 0)
                {
                    can_tx_mailbox = (int8_t)result;
                }
                else
                {
                    can_last_tx_status = -2;
                }
            }
        }
    }
}
