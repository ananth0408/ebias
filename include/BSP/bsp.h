
#ifndef BSP_H
#define BSP_H

#include "ch32fun.h"
#include <stdint.h>

/* CAN message IDs */
#define CAN_SYNC_ID 0x000U
#define CAN_EBIAS_ID 0x041U

/* CAN FIFO selection */
#define CAN_FIFO 0U

/*
 * CAN clock = 36 MHz
 *
 * Prescaler = 4
 * SJW       = 3 TQ
 * BS1       = 14 TQ
 * BS2       = 3 TQ
 *
 * Total = 18 TQ
 * Bitrate = 36 MHz / (4 * 18) = 500 kbps
 *
 * Equivalent timing to friend's configuration.
 */
#define CAN_BAUD_500K \
    ((2U << 24) | (2U << 20) | (13U << 16) | 3U)

/* CAN frame structure */
typedef struct
{
    uint32_t id;
    uint8_t dlc;

    union
    {
        uint8_t bytes[8];
        uint16_t halfwords[4];
        uint32_t words[2];
    } data;

} CAN_Frame_t;

/* Global timing variables */
extern volatile uint32_t system_ms;
extern volatile uint32_t last_sync_time;

/* CAN functions */
void CAN_BSP_Init(void);
void CAN_Receive(CAN_Frame_t *frame, uint8_t fifo);
int CAN_Transmit(const CAN_Frame_t *frame);
int CAN_TxCheck(uint8_t mailbox);

/* Timer */
void TIM3_Init(void);

#endif
