/*******************************************************************************
 * File Name: SelfTest_UART_slave_message.c
 *
 * Description:
 *  This file provides the source code to the API for the UART slave
 *  packet protocol.
 *
 * Note:
 *  Protocol description
 *  Master(A) slave(B) communication:
 *     |---|    --- Request send --->    |---|
 *     | A |    {Wait for respond}       | B |
 *     |---|    <--- Respond send ---    |---|
 *  Packet format:
 *  <STX><ADDR><DL><[Data bytes length equal DL]><CRCH><CRCL>
 *  STX  - 0x02 starts the packet marker. The inique byte of the start packet.
 *  ADDR - The device address.
 *  DL   - The data length in bytes [1..255].
 *  CRCH - MSB of CRC-16 calculated from ADDR to the last data byte.
 *  CRCL - LSB of CRC-16 calculated from ADDR to the last data byte.
 *  If there is a byte <ADDR> <DL> <[Data]> or <[CRC]> that equals STX,
 *  then it is exchanged with the two-byte sequence <ESC><STX+1>.
 *  If there is a byte <ADDR> <DL> <[Data]> or <[CRC]> that equals ESC.
 *  then it is exchanged with the two-byte sequence <ESC><ESC+1>.
 *
 ********************************************************************************
 * (c) 2023-2026, Infineon Technologies AG, or an affiliate of Infineon
 * Technologies AG. All rights reserved.
 * This software, associated documentation and materials ("Software") is
 * owned by Infineon Technologies AG or one of its affiliates ("Infineon")
 * and is protected by and subject to worldwide patent protection, worldwide
 * copyright laws, and international treaty provisions. Therefore, you may use
 * this Software only as provided in the license agreement accompanying the
 * software package from which you obtained this Software. If no license
 * agreement applies, then any use, reproduction, modification, translation, or
 * compilation of this Software is prohibited without the express written
 * permission of Infineon.
 *
 * Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
 * IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
 * THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
 * SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
 * Infineon reserves the right to make changes to the Software without notice.
 * You are responsible for properly designing, programming, and testing the
 * functionality and safety of your intended application of the Software, as
 * well as complying with any legal requirements related to its use. Infineon
 * does not guarantee that the Software will be free from intrusion, data theft
 * or loss, or other breaches ("Security Breaches"), and Infineon shall have
 * no liability arising out of any Security Breaches. Unless otherwise
 * explicitly approved by Infineon, the Software may not be used in any
 * application where a failure of the Product or any consequences of the use
 * thereof can reasonably be expected to result in personal injury.
 ********************************************************************************/

/*******************************************************************************
 * Includes
 ********************************************************************************/

#include "cy_pdl.h"
#include "SelfTest_CRC_calc.h"
#include "SelfTest_UART_slave_message.h"

/*******************************************************************************
 * Macros
 ********************************************************************************/

/* Received buffer size */
#define MAX_MESSAGE_SIZE     (40u)

/* Define UART message rstatus */
#define UMS_RECEIVE_START    (0u)
#define UMS_RECEIVE_ADDR     (1u)
#define UMS_RECEIVE_DL       (2u)
#define UMS_RECEIVE_DATA     (3u)
#define UMS_RECEIVE_CRC_H    (4u)
#define UMS_RECEIVE_CRC_L    (5u)
#define UMS_RECEIVE_COMPLETE (6u)

/* Define UART message tstatus */
#define UMS_SEND_START       (0u)
#define UMS_SEND_ADDR        (1u)
#define UMS_SEND_DL          (2u)
#define UMS_SEND_DATA        (3u)
#define UMS_SEND_CRC_H       (4u)
#define UMS_SEND_CRC_L       (5u)
#define UMS_SEND_COMPLETE    (6u)

/* Define the protocol control symbols */
#if !defined(STX)
/* Packet Start unique symbol */
#define STX                  (0x02u)
#endif /* End STX */

#if !defined(ESC)
/* 2-byte change symbol */
#define ESC                  (0x1Bu)
#endif /* End ESC */

/*******************************************************************************
* Function Prototypes
*******************************************************************************/

static void UART_MessageTxSlaveInt(uint32_t IntMask);
static void UART_MessageRxSlaveInt(uint32_t IntMask);


/* Protocol slave control status structure */
static struct
{
    CySCB_Type* scb_base;
    uint8_t address;
    uint8_t message[MAX_MESSAGE_SIZE];
    uint8_t rxcnt;
    volatile uint8_t rlen;
    uint16_t rcrc;
    uint8_t rescflg;
    volatile uint8_t rstatus;
    uint8_t* volatile txptr;
    volatile uint8_t txcnt;
    volatile uint16_t tcrc;
    volatile uint8_t tescflg;
    volatile uint8_t tstatus;
    volatile uint8_t gstatus;
} UART_Slave_Struct;




/*****************************************************************************
* Function Name: UART_MessageTxSlaveInt
******************************************************************************
*
* Summary:
* UART transmission interrupt
*
* Parameters:
*  IntMask - uart interrupt source mask
*
* Return:
* NONE
*
* Theory:
* This function provides data transmitting and forms packets.
*
*****************************************************************************/
static void UART_MessageTxSlaveInt(uint32_t IntMask)
{
    /* Check if is possible to put a new byte into TX buffer. */
    switch (UART_Slave_Struct.tstatus)
    {
        case UMS_SEND_START:

            /* Send STX */
            (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base, STX);

            /* Interrupt only when physical transmission completed */
            UART_Slave_Struct.tstatus = UMS_SEND_ADDR;

            /* Reset TX crc*/
            UART_Slave_Struct.tcrc = 0u;
            break;

        case UMS_SEND_ADDR:

            /* Send Address */
            if (UART_Slave_Struct.tescflg != 0u)
            {
                /* Send the changed address */
                const uint16_t uart_slave_struct_tcrc = UART_Slave_Struct.tcrc;
                const uint8_t uart_slave_struct_address = UART_Slave_Struct.address;
                UART_Slave_Struct.tescflg = 0u;
                (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base,
                                      (uint32_t)uart_slave_struct_address + 1u);

                UART_Slave_Struct.tstatus = UMS_SEND_DL;
                UART_Slave_Struct.tcrc =
                    SelfTests_CRC16_CCITT_Byte(uart_slave_struct_tcrc,
                                               uart_slave_struct_address + 1u);
            }
            else
            {
                const uint8_t uart_slave_struct_address = UART_Slave_Struct.address;
                if ((uart_slave_struct_address == STX) || (uart_slave_struct_address == ESC))
                {
                    /* Change the procedure */
                    UART_Slave_Struct.tescflg = 1u;
                    (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base, ESC);

                    UART_Slave_Struct.tcrc =
                        SelfTests_CRC16_CCITT_Byte(UART_Slave_Struct.tcrc, ESC);
                }
                else
                {
                    const uint16_t uart_slave_struct_tcrc = UART_Slave_Struct.tcrc;
                    /* Send the address */
                    (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base,
                                          (uint32_t)uart_slave_struct_address);

                    UART_Slave_Struct.tstatus = UMS_SEND_DL;
                    UART_Slave_Struct.tcrc =
                        SelfTests_CRC16_CCITT_Byte(uart_slave_struct_tcrc,
                                                   uart_slave_struct_address);
                }
            }
            break;

        case UMS_SEND_DL:

            /* Send Pack length */
            if (UART_Slave_Struct.tescflg != 0u)
            {
                /* Send the changed length */
                const uint16_t uart_slave_struct_tcrc = UART_Slave_Struct.tcrc;
                const uint8_t uart_slave_struct_txcnt = UART_Slave_Struct.txcnt;
                UART_Slave_Struct.tescflg = 0u;
                (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base,
                                      (uint32_t)uart_slave_struct_txcnt + 1u);

                UART_Slave_Struct.tstatus = UMS_SEND_DATA;
                UART_Slave_Struct.tcrc =
                    SelfTests_CRC16_CCITT_Byte(uart_slave_struct_tcrc,
                                               uart_slave_struct_txcnt + 1u);
            }
            else
            {
                const uint8_t uart_slave_struct_txcnt = UART_Slave_Struct.txcnt;
                if ((uart_slave_struct_txcnt == STX) || (uart_slave_struct_txcnt == ESC))
                {
                    /* Change the procedure */
                    UART_Slave_Struct.tescflg = 1u;
                    (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base, ESC);
                    UART_Slave_Struct.tcrc =
                        SelfTests_CRC16_CCITT_Byte(UART_Slave_Struct.tcrc, ESC);
                }
                else
                {
                    const uint16_t uart_slave_struct_tcrc = UART_Slave_Struct.tcrc;
                    /* Send the length */
                    (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base,
                                          (uint32_t)uart_slave_struct_txcnt);

                    UART_Slave_Struct.tstatus = UMS_SEND_DATA;
                    UART_Slave_Struct.tcrc = SelfTests_CRC16_CCITT_Byte(uart_slave_struct_tcrc,
                                                                        uart_slave_struct_txcnt);
                }
            }
            break;

        case UMS_SEND_DATA:

            /* Send Data bytes */
            if (UART_Slave_Struct.tescflg != 0u)
            {
                /* Send the changed data */
                const uint16_t uart_slave_struct_tcrc = UART_Slave_Struct.tcrc;
                const uint8_t uart_slave_struct_txptr = *UART_Slave_Struct.txptr;
                UART_Slave_Struct.tescflg = 0u;
                (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base,
                                      (uint32_t)uart_slave_struct_txptr + 1u);
                UART_Slave_Struct.tcrc = SelfTests_CRC16_CCITT_Byte(uart_slave_struct_tcrc,
                                                                    uart_slave_struct_txptr + 1u);

                UART_Slave_Struct.txptr++;
                UART_Slave_Struct.txcnt--;
            }
            else
            {
                const uint8_t uart_slave_struct_txptr = *UART_Slave_Struct.txptr;
                if ((uart_slave_struct_txptr == STX) || (uart_slave_struct_txptr == ESC))
                {
                    /* Change the procedure */
                    UART_Slave_Struct.tescflg = 1u;
                    (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base, ESC);
                    UART_Slave_Struct.tcrc =
                        SelfTests_CRC16_CCITT_Byte(UART_Slave_Struct.tcrc, ESC);
                }
                else
                {
                    const uint16_t uart_slave_struct_tcrc = UART_Slave_Struct.tcrc;
                    /* Send data */
                    (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base,
                                          (uint32_t)uart_slave_struct_txptr);
                    UART_Slave_Struct.tcrc = SelfTests_CRC16_CCITT_Byte(uart_slave_struct_tcrc,
                                                                        uart_slave_struct_txptr);

                    UART_Slave_Struct.txptr++;
                    UART_Slave_Struct.txcnt--;
                }
            }

            if (UART_Slave_Struct.txcnt == 0u)
            {
                /* All data sent
                 * Disable the buffer empty interrupt
                 * and wait for sending all bytes
                 * for CRC calculation */
                UART_Slave_Struct.tstatus = UMS_SEND_CRC_H;
            }
            break;

        case UMS_SEND_CRC_H:

            /* Send High byte of CRC16 */
            if (UART_Slave_Struct.tescflg != 0u)
            {
                /* Send the changed MSB of CRC */
                UART_Slave_Struct.tescflg = 0u;
                (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base,
                                      ((uint32_t)UART_Slave_Struct.tcrc >> 8u) + 1u);
                UART_Slave_Struct.tstatus = UMS_SEND_CRC_L;
            }
            else
            {
                uint8_t uart_slave_struct_tcrc = (uint8_t)(UART_Slave_Struct.tcrc >> 8u);
                if ((uart_slave_struct_tcrc == STX) || (uart_slave_struct_tcrc == ESC))
                {
                    /* Change the procedure */
                    UART_Slave_Struct.tescflg = 1u;
                    (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base, ESC);
                }
                else
                {
                    /* Send MSB of CRC */
                    (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base,
                                          (uint32_t)UART_Slave_Struct.tcrc >> 8u);
                    UART_Slave_Struct.tstatus = UMS_SEND_CRC_L;
                }
            }
            break;

        case UMS_SEND_CRC_L:

            /* Send the Low byte of CRC16 */
            if (UART_Slave_Struct.tescflg != 0u)
            {
                /* Send the changed LSB of CRC */
                UART_Slave_Struct.tescflg = 0u;
                (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base,
                                      (uint32_t)UART_Slave_Struct.tcrc + 1u);
                UART_Slave_Struct.tstatus = UMS_SEND_COMPLETE;
            }
            else
            {
                uint8_t uart_slave_struct_tcrc = (uint8_t)(UART_Slave_Struct.tcrc);
                if ((uart_slave_struct_tcrc == STX) || (uart_slave_struct_tcrc == ESC))
                {
                    /* Change the procedure */
                    UART_Slave_Struct.tescflg = 1u;
                    (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base, ESC);
                }
                else
                {
                    /* Send LSB of CRC */
                    (void)Cy_SCB_UART_Put(UART_Slave_Struct.scb_base,
                                          (uint32_t)UART_Slave_Struct.tcrc);

                    UART_Slave_Struct.tstatus = UMS_SEND_COMPLETE;
                }
            }
            break;

        case UMS_SEND_COMPLETE:

            /* Physical end of packet's transmit */
            Cy_SCB_SetTxInterruptMask(UART_Slave_Struct.scb_base, 0UL);

            UART_Slave_Struct.rstatus = UMS_RECEIVE_START;
            UART_Slave_Struct.gstatus = UM_IDLE;

            /* End of response */
            break;

        default:
            /* Do not get here */
            break;
    }

    Cy_SCB_ClearTxInterrupt(UART_Slave_Struct.scb_base, IntMask);
}


/*****************************************************************************
* Function Name: UART_MessageRxSlaveInt
******************************************************************************
*
* Summary:
* UART receiving interrupt
*
* Parameters:
*  IntMask - uart interrupt source mask
*
* Return:
* NONE
*
* Theory:
* This function provides data receiving and it ejecting from packets.
*
*****************************************************************************/
static void UART_MessageRxSlaveInt(uint32_t IntMask)
{
    /* Get the received byte from HW buffer */
    uint8_t bt;

    if (IntMask == CY_SCB_RX_INTR_NOT_EMPTY)
    {
        bt = (uint8_t)Cy_SCB_UART_Get(UART_Slave_Struct.scb_base);
        Cy_SCB_ClearRxInterrupt(UART_Slave_Struct.scb_base, IntMask);

        const uint8_t uart_slave_struct_gstatus = UART_Slave_Struct.gstatus;
        if ((bt == STX) && (uart_slave_struct_gstatus != UM_PACKREADY))
        {
            /* STX received, start the packet analyses */
            UART_Slave_Struct.rstatus = UMS_RECEIVE_ADDR;
            UART_Slave_Struct.rcrc = 0u;
        }
        else
        {
            const uint8_t uart_slave_struct_rstatus = UART_Slave_Struct.rstatus;
            /* Update CRC */
            if ((uart_slave_struct_rstatus != UMS_RECEIVE_CRC_H) &&
                (uart_slave_struct_rstatus != UMS_RECEIVE_CRC_L))
            {
                UART_Slave_Struct.rcrc = SelfTests_CRC16_CCITT_Byte(UART_Slave_Struct.rcrc, bt);
            }

            /* The received byte does not equal STX */
            if (bt == ESC)
            {
                /* ESC received, set a flag and analyze the next byte */
                UART_Slave_Struct.rescflg = 1u;
            }
            else
            {
                if (UART_Slave_Struct.rescflg != 0u)
                {
                    /* The previous byte was ESC, change the 2-byte sequence to one-byte */
                    UART_Slave_Struct.rescflg = 0u;
                    bt -= 1u;
                }

                /* analyze byte */
                switch (UART_Slave_Struct.rstatus)
                {
                    case UMS_RECEIVE_ADDR:

                        /* Receive address */
                        if (bt != UART_Slave_Struct.address)
                        {
                            /* Invalid address, wait for another packet */
                            UART_Slave_Struct.rstatus = UMS_RECEIVE_START;
                        }
                        else
                        {
                            /* The address is valid, receive the data size */
                            UART_Slave_Struct.rstatus = UMS_RECEIVE_DL;
                        }
                        break;

                    case UMS_RECEIVE_DL:

                        /* Receive the packet data length
                         * and store this value for
                         * detecting the end of data bytes */
                        UART_Slave_Struct.rlen = bt;
                        UART_Slave_Struct.rstatus = UMS_RECEIVE_DATA;
                        UART_Slave_Struct.rxcnt = 0u;
                        break;

                    case UMS_RECEIVE_DATA:

                        /* Receive the packet data
                         * Change the 2-byte sequence and
                         * store data to the buffer */
                        if (UART_Slave_Struct.rxcnt < MAX_MESSAGE_SIZE)
                        {
                            UART_Slave_Struct.message[UART_Slave_Struct.rxcnt] = bt;
                            UART_Slave_Struct.rxcnt++;
                        }

                        /* All data bytes received ? */
                        if (UART_Slave_Struct.rxcnt >= UART_Slave_Struct.rlen)
                        {
                            /* Stop crc calculation
                             * Store CRC value */
                            UART_Slave_Struct.rstatus = UMS_RECEIVE_CRC_H;
                        }
                        break;

                    case UMS_RECEIVE_CRC_H:

                        /* Receive CRC16 high byte */
                        if (bt == (uint8_t)(UART_Slave_Struct.rcrc >> 8u))
                        {
                            UART_Slave_Struct.rstatus = UMS_RECEIVE_CRC_L;
                        }
                        else
                        {
                            /* The packet is broken */
                            UART_Slave_Struct.rstatus = UMS_RECEIVE_START;
                        }
                        break;

                    case UMS_RECEIVE_CRC_L:

                        /* Receive CRC16 low byte */
                        if (bt == (uint8_t)(UART_Slave_Struct.rcrc & 0xFFu))
                        {
                            /* The packet is received */
                            UART_Slave_Struct.rstatus = UMS_RECEIVE_COMPLETE;
                            UART_Slave_Struct.gstatus = UM_PACKREADY;
                        }
                        else
                        {
                            /* The packet is broken */
                            UART_Slave_Struct.rstatus = UMS_RECEIVE_START;
                        }
                        break;

                    default:
                        /* Do not get here */
                        break;
                }
            }
        }
    }
}


/*****************************************************************************
* Function Name: UART_SlaveIntHandler
******************************************************************************
*
* Summary:
* UART receiving/transmitting int handler
*
* Parameters:
* NONE
*
* Return:
* NONE
*
* Theory:
*
*****************************************************************************/
void UartMesSlave_Msg_ISR(void)
{
    uint32_t txIntStatus, rxIntStatus;

    txIntStatus = Cy_SCB_GetTxInterruptStatusMasked(UART_Slave_Struct.scb_base);
    rxIntStatus = Cy_SCB_GetRxInterruptStatusMasked(UART_Slave_Struct.scb_base);

    if (rxIntStatus != 0u)
    {
        UART_MessageRxSlaveInt(rxIntStatus);
    }

    if (txIntStatus != 0u)
    {
        UART_MessageTxSlaveInt(txIntStatus);
    }
}


/*****************************************************************************
* Function Name: UartMesSlave_Init
******************************************************************************
*
* Summary:
*  Initialize UART slave protocol unit
*
* Parameters:
*  CySCB_Type* uart_base - The pointer to the slave UART SCB instance.
*  uint8_t address - The slave bus address.
*
* Return:
*  NONE
*
* Theory:
*  This function starts the required components and
*  initializes the control status structure.
*
*****************************************************************************/
void UartMesSlave_Init(CySCB_Type* uart_base, uint8_t address)
{
    /* Set initial data to control the status structure. */
    UART_Slave_Struct.scb_base = uart_base;
    UART_Slave_Struct.address = address;
    UART_Slave_Struct.gstatus = UM_IDLE;
    UART_Slave_Struct.rstatus = UMS_RECEIVE_START;
    UART_Slave_Struct.tstatus = UMS_SEND_COMPLETE;
    UART_Slave_Struct.rescflg = 0u;

    /* start components */
    Cy_SCB_UART_Enable(UART_Slave_Struct.scb_base);
    Cy_SCB_SetTxInterruptMask(UART_Slave_Struct.scb_base, 0UL);
    Cy_SCB_SetRxInterruptMask(UART_Slave_Struct.scb_base, CY_SCB_RX_INTR_NOT_EMPTY);
    Cy_SCB_UART_ClearRxFifo(UART_Slave_Struct.scb_base);
    Cy_SCB_UART_ClearTxFifo(UART_Slave_Struct.scb_base);
}


/*****************************************************************************
* Function Name: UartMesSlave_DeInit
******************************************************************************
*
* Summary:
*  De-initialize the UART slave protocol unit. Disables all interrupts,
*  flushes the TX/RX FIFOs, disables the UART peripheral, and resets the
*  internal control status structure.
*
* Parameters:
*  NONE
*
* Return:
*  NONE
*
*****************************************************************************/
void UartMesSlave_DeInit(void)
{
    if (UART_Slave_Struct.scb_base != NULL)
    {
        /* Disable TX and RX interrupts */
        Cy_SCB_SetTxInterruptMask(UART_Slave_Struct.scb_base, 0UL);
        Cy_SCB_SetRxInterruptMask(UART_Slave_Struct.scb_base, 0UL);

        /* Flush FIFOs */
        Cy_SCB_UART_ClearTxFifo(UART_Slave_Struct.scb_base);
        Cy_SCB_UART_ClearRxFifo(UART_Slave_Struct.scb_base);

        /* Disable the UART peripheral */
        Cy_SCB_UART_Disable(UART_Slave_Struct.scb_base, NULL);

        /* Reset internal state */
        UART_Slave_Struct.gstatus  = UM_IDLE;
        UART_Slave_Struct.rstatus  = UMS_RECEIVE_START;
        UART_Slave_Struct.tstatus  = UMS_SEND_COMPLETE;
        UART_Slave_Struct.rescflg  = 0u;
        UART_Slave_Struct.tescflg  = 0u;
        UART_Slave_Struct.scb_base = NULL;
    }
}


/*****************************************************************************
* Function Name: UartMesSlave_State
******************************************************************************
*
* Summary:
* Returns the current slave unit state.
*
* Parameters:
* NONE
*
* Return:
* UM_IDLE      - The unit to wait for the packet from master.
* UM_PACKREADY - The unit to receive the packet with the marker and
*                a respond must be sent.
* UM_RESPOND   - Unit send responce.
*
*****************************************************************************/
uint8_t UartMesSlave_State(void)
{
    return UART_Slave_Struct.gstatus;
}


/*****************************************************************************
* Function Name: UartMesSlave_GetDataSize
******************************************************************************
*
* Summary:
* Returns the received data size.
*
* Parameters:
* NONE
*
* Return:
*   Received the data size inthe  buffer, the result is valid only if the unit state is UM_PACKREADY.
*   Use UartMesSlave_State() to check this condition.
*
*****************************************************************************/
uint8_t UartMesSlave_GetDataSize(void)
{
    uint8_t ret = 0u;

    if (UART_Slave_Struct.gstatus == UM_PACKREADY)
    {
        ret = UART_Slave_Struct.rlen;
    }

    return ret;
}


/*****************************************************************************
* Function Name: UartMesSlave_Respond
******************************************************************************
*
* Summary:
* Start the background sending of the respond.
*
* Parameters:
* txd  - The pointer to sent data.
* tlen - The size of sent data in bytes.
*
* Return:
* If the unit starts a response process and the function returns 0.
* If not (because IDLE or RESPOND state) the function returns 1.
* Use UartMesSlave_State() to check this condition.
*
*****************************************************************************/
uint8_t UartMesSlave_Respond(uint8_t* txd, uint8_t tlen)
{
    uint8_t ret = UART_SLAVE_RESPOND_STARTED_STATUS;

    const uint8_t uart_slave_struct_gstatus = UART_Slave_Struct.gstatus;
    /* Check if it possible to start responding */
    if ((tlen == 0u) || (uart_slave_struct_gstatus == UM_IDLE))
    {
        ret = UART_SLAVE_RESPOND_NOT_STARTED_STATUS;
    }
    else
    {
        /* Init the structure */
        UART_Slave_Struct.tcrc = 0u;
        UART_Slave_Struct.rcrc = 0u;
        UART_Slave_Struct.txptr = txd;
        UART_Slave_Struct.txcnt = tlen;
        UART_Slave_Struct.tescflg = 0u;
        UART_Slave_Struct.tstatus = UMS_SEND_START;
        UART_Slave_Struct.gstatus = UM_RESPOND;

        /* Enable the interrupts and start the process */
        Cy_SCB_SetTxInterruptMask(UART_Slave_Struct.scb_base,
                                  CY_SCB_TX_INTR_NOT_FULL | CY_SCB_TX_INTR_UART_DONE);
    }

    return ret;
}


/*****************************************************************************
* Function Name: UartMesSlave_GetDataPtr
******************************************************************************
*
* Summary:
* Returns a pointer to the received data buffer.
*
* Parameters:
* NONE
*
* Return:
* The pointer to the received data buffer.
*
*****************************************************************************/
volatile uint8_t* UartMesSlave_GetDataPtr(void)
{
    return UART_Slave_Struct.message;
}


/* [] END OF FILE */
