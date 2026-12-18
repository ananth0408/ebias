
#include "BSP/bsp.h"
#include <stdint.h>

/* =========================================================
   REGISTER ACCESS
   ========================================================= */

#define REG32(addr) (*(volatile uint32_t *)(addr))

/* RCC */
#define RCC_APB2PCENR REG32(0x40021018)
#define RCC_APB1PCENR REG32(0x4002101C)

/* AFIO */
#define AFIO_PCFR1 REG32(0x40010004)

/* GPIOB */
#define GPIOB_CFGHR REG32(0x40010C04)

/* CAN1 */
#define CAN_CTLR REG32(0x40006400)
#define CAN_STATR REG32(0x40006404)
#define CAN_TSTATR REG32(0x40006408)
#define CAN_RFIFO0 REG32(0x4000640C)
#define CAN_RFIFO1 REG32(0x40006410)
#define CAN_INTENR REG32(0x40006414)
#define CAN_BTIMER REG32(0x4000641C)

/* CAN filters */
#define CAN_FCTLR REG32(0x40006600)
#define CAN_FMCFGR REG32(0x40006604)
#define CAN_FSCFGR REG32(0x4000660C)
#define CAN_FAFIFOR REG32(0x40006614)
#define CAN_FWR REG32(0x4000661C)
#define CAN_FILTER0_FR1 REG32(0x40006640)
#define CAN_FILTER0_FR2 REG32(0x40006644)

/* CAN transmit mailboxes */
#define CAN_TX_BASE 0x40006580

#define CAN_TX_TIR(n) \
    REG32(CAN_TX_BASE + (n) * 0x10U)

#define CAN_TX_TDTR(n) \
    REG32(CAN_TX_BASE + (n) * 0x10U + 0x04U)

#define CAN_TX_TDLR(n) \
    REG32(CAN_TX_BASE + (n) * 0x10U + 0x08U)

#define CAN_TX_TDHR(n) \
    REG32(CAN_TX_BASE + (n) * 0x10U + 0x0CU)

/* CAN receive mailboxes */
#define CAN_RX_BASE 0x400065B0

#define CAN_RX_RIR(n) \
    REG32(CAN_RX_BASE + (n) * 0x10U)

#define CAN_RX_RDTR(n) \
    REG32(CAN_RX_BASE + (n) * 0x10U + 0x04U)

#define CAN_RX_RDLR(n) \
    REG32(CAN_RX_BASE + (n) * 0x10U + 0x08U)

#define CAN_RX_RDHR(n) \
    REG32(CAN_RX_BASE + (n) * 0x10U + 0x0CU)

/* TIM3 */
#define TIM3_CTLR1 REG32(0x40000400)
#define TIM3_DMAINTENR REG32(0x4000040C)
#define TIM3_INTFR REG32(0x40000410)
#define TIM3_SWEVGR REG32(0x40000414)
#define TIM3_PSC REG32(0x40000428)
#define TIM3_ATRLR REG32(0x4000042C)

/* PFIC */
#define PFIC_IENR2 REG32(0xE000E104)

/* CH32V203 PFIC interrupt numbers */
#define CAN_RX0_IRQ 36U
#define TIM3_IRQ 45U

/* =========================================================
   BIT DEFINITIONS
   ========================================================= */

/* CAN control */
#define CAN_SLEEP (1U << 1)
#define CAN_INRQ (1U << 0)
#define CAN_NART (1U << 4)

/* CAN status */
#define CAN_INAK (1U << 0)

/* CAN transmit status */
#define CAN_TME0 (1U << 26)
#define CAN_TME1 (1U << 27)
#define CAN_TME2 (1U << 28)

/* CAN interrupt */
#define CAN_FMPIE0 (1U << 1)

/* CAN FIFO */
#define CAN_FMP0 (3U << 0)
#define CAN_RFOM0 (1U << 5)

/* CAN identifier */
#define CAN_IDE (1U << 2)
#define CAN_STID_MASK 0x7FFU
#define CAN_EXID_MASK 0x1FFFFFFFU

/* CAN transmission */
#define CAN_TXRQ (1U << 0)

/* CAN filters */
#define CAN_FINIT (1U << 0)

/* TIM3 */
#define TIM_UIE (1U << 0)
#define TIM_UIF (1U << 0)
#define TIM_CEN (1U << 0)

/* CAN transmission completion flags */
#define CAN_RQCP_BIT(n) (1U << ((n) * 8U))
#define CAN_TXOK_BIT(n) (1U << ((n) * 8U + 1U))

/* =========================================================
   GLOBAL VARIABLES
   ========================================================= */

volatile uint32_t system_ms = 0;
volatile uint32_t last_sync_time = 0;

/* =========================================================
   CAN INITIALISATION
   ========================================================= */

void CAN_BSP_Init(void)
{
    /* Enable GPIOB and AFIO clocks */
    RCC_APB2PCENR |= (1U << 3) | (1U << 0);

    /* Enable CAN1 clock */
    RCC_APB1PCENR |= (1U << 25);

    /* CAN remapping to PB8 and PB9 */
    AFIO_PCFR1 &= ~(3U << 13);
    AFIO_PCFR1 |= (2U << 13);

    /*
       PB8 = Floating input (CAN RX)
       PB9 = Alternate-function push-pull (CAN TX)
    */
    GPIOB_CFGHR &= ~((0xFU << 0) | (0xFU << 4));
    GPIOB_CFGHR |= ((0x4U << 0) | (0xBU << 4));

    /* Enter CAN initialisation mode */
    CAN_CTLR &= ~CAN_SLEEP;
    CAN_CTLR |= CAN_INRQ;

    while (!(CAN_STATR & CAN_INAK))
    {
    }

    /* Enable automatic retransmission */
    CAN_CTLR &= ~CAN_NART;

    /*
       CAN clock = 36 MHz

       Prescaler = 4
       SJW = 3 TQ
       BS1 = 14 TQ
       BS2 = 3 TQ

       Bitrate = 500 kbps
    */
    CAN_BTIMER = CAN_BAUD_500K;

    /* =====================================================
       FILTER CONFIGURATION
       Match friend's synchronisation filter.
       Standard data frame, ID 0x000, FIFO0.
       ===================================================== */

    CAN_FCTLR |= CAN_FINIT;

    /* Filter 0: 32-bit mask mode */
    CAN_FMCFGR &= ~(1U << 0);

    /* Filter 0: 32-bit scale */
    CAN_FSCFGR |= (1U << 0);

    /* Filter 0 assigned to FIFO0 */
    CAN_FAFIFOR &= ~(1U << 0);

    /*
       FR1 = standard identifier 0x000
       FR2 = mask all identifier/control bits

       Only standard data frames with ID 0x000
       should pass this filter.
    */
    CAN_FILTER0_FR1 = (CAN_SYNC_ID << 21);
    CAN_FILTER0_FR2 = 0xFFFFFFFFU;

    /* Activate filter 0 */
    CAN_FWR |= (1U << 0);

    /* Exit filter initialisation mode */
    CAN_FCTLR &= ~CAN_FINIT;

    /* =====================================================
       RESTORE CAN RX0 INTERRUPT
       ===================================================== */

    /* Enable FIFO0 message-pending interrupt */
    CAN_INTENR |= CAN_FMPIE0;

    /* Enable CAN RX0 interrupt in PFIC */
    PFIC_IENR2 |= (1U << (CAN_RX0_IRQ - 32U));

    /* Exit CAN initialisation mode */
    CAN_CTLR &= ~CAN_INRQ;

    while (CAN_STATR & CAN_INAK)
    {
    }
}

/* =========================================================
   TIM3 INITIALISATION
   1 ms system tick
   ========================================================= */

void TIM3_Init(void)
{
    RCC_APB1PCENR |= (1U << 1);

    /*
       TIM3 clock = 72 MHz
       Prescaler = 71
       Counter = 1 MHz
       ARR = 999
       Update = 1 kHz
    */

    TIM3_CTLR1 &= ~TIM_CEN;

    TIM3_PSC = 71U;
    TIM3_ATRLR = 999U;

    TIM3_SWEVGR = (1U << 0);

    /* Clear update interrupt flag */
    TIM3_INTFR = ~TIM_UIF;

    /* Enable update interrupt */
    TIM3_DMAINTENR |= TIM_UIE;

    /* Enable TIM3 interrupt */
    PFIC_IENR2 |= (1U << (TIM3_IRQ - 32U));

    /* Start timer */
    TIM3_CTLR1 |= TIM_CEN;
}

/* =========================================================
   TIM3 INTERRUPT HANDLER
   ========================================================= */

void TIM3_IRQHandler(void) __attribute__((interrupt));

void TIM3_IRQHandler(void)
{
    if (TIM3_INTFR & TIM_UIF)
    {
        TIM3_INTFR = ~TIM_UIF;
        system_ms++;
    }
}

/* =========================================================
   CAN RECEIVE
   ========================================================= */

void CAN_Receive(CAN_Frame_t *frame, uint8_t fifo)
{
    if (frame == 0 || fifo > 1U)
        return;

    uint32_t rir = CAN_RX_RIR(fifo);
    uint32_t rdtr = CAN_RX_RDTR(fifo);

    /* Extract identifier */
    if (rir & CAN_IDE)
    {
        frame->id = (rir >> 3) & CAN_EXID_MASK;
    }
    else
    {
        frame->id = (rir >> 21) & CAN_STID_MASK;
    }

    /* Extract DLC */
    frame->dlc = rdtr & 0x0FU;

    if (frame->dlc > 8U)
        frame->dlc = 8U;

    /* Extract data */
    frame->data.words[0] = CAN_RX_RDLR(fifo);
    frame->data.words[1] = CAN_RX_RDHR(fifo);

    /* Release FIFO mailbox */
    if (fifo == 0U)
    {
        CAN_RFIFO0 |= CAN_RFOM0;
    }
    else
    {
        CAN_RFIFO1 |= CAN_RFOM0;
    }
}

/* =========================================================
   CAN TRANSMIT
   ========================================================= */

int CAN_Transmit(const CAN_Frame_t *frame)
{
    int mailbox = -1;

    if (frame == 0 || frame->id > 0x7FFU || frame->dlc > 8U)
        return -1;

    /* Find available mailbox */
    if (CAN_TSTATR & CAN_TME0)
        mailbox = 0;
    else if (CAN_TSTATR & CAN_TME1)
        mailbox = 1;
    else if (CAN_TSTATR & CAN_TME2)
        mailbox = 2;

    if (mailbox < 0)
        return -1;

    /* Clear previous completion flag */
    CAN_TSTATR = CAN_RQCP_BIT(mailbox);

    /* Load standard 11-bit identifier */
    CAN_TX_TIR(mailbox) = (frame->id << 21);

    /* Load DLC */
    CAN_TX_TDTR(mailbox) = frame->dlc & 0x0FU;

    /* Load payload */
    CAN_TX_TDLR(mailbox) = frame->data.words[0];
    CAN_TX_TDHR(mailbox) = frame->data.words[1];

    /* Request transmission */
    CAN_TX_TIR(mailbox) |= CAN_TXRQ;

    return mailbox;
}

/* =========================================================
   CAN TRANSMISSION COMPLETION CHECK
   ========================================================= */

int CAN_TxCheck(uint8_t mailbox)
{
    if (mailbox > 2U)
        return -1;

    uint32_t rqcp = CAN_RQCP_BIT(mailbox);
    uint32_t status = CAN_TSTATR;

    /* Still transmitting */
    if (!(status & rqcp))
        return 0;

    /* TXOK means successful transmission and hardware ACK */
    int result = (status & CAN_TXOK_BIT(mailbox)) ? 1 : -1;

    /* Clear completion flag */
    CAN_TSTATR = rqcp;

    return result;
}
