/*******************************************************************************
* File Name: SelfTest_HPDMA.c
*
* Description:
*  This file provides the source code for the HPDMA (AXIDMAC) self test.
*
*******************************************************************************
* (c) 2026, Infineon Technologies AG, or an affiliate of Infineon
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
*******************************************************************************/
#include "SelfTest_HPDMA.h"
#include "SelfTest_ErrorInjection.h"

#if defined(CY_IP_MXSAXIDMAC)

/** HPDMA data transfer timeout, in microsecond polling iterations */
#define SELFTEST_HPDMA_TIMEOUT   (50UL)

/* SAXI_DMAC (AXIDMAC/HPDMA)'s data engine is a system AXI bus master and
 * cannot reach CM55's default local/internal RAM (.bss); its buffers must be
 * placed in bus-visible memory (SOCMEM, .cy_socmem_data) whenever this test
 * runs on CM55, independent of whether D-cache is enabled. */
#if defined (ENABLE_CM55_DATA_CACHE) || (CY_CPU_CORTEX_M55)
/* uint64_t (not uint32_t) so the compiler guarantees natural 8-byte
 * alignment for this block - this lets the AXIDMAC engine execute the whole
 * 64-byte transfer using full 64-bit-wide AXI bus beats (SAXI_DMAC's data
 * engine is a 64-bit AXI bus master per the device TRM), rather than
 * silently falling back to narrower beats due to insufficient address
 * alignment. */
CY_SECTION(".cy_socmem_data") static uint64_t stlHpdma_dataSrc0[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
CY_SECTION(".cy_socmem_data") static uint8_t stlHpdma_dataSrc1[66] =
{
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff
};

/* Explicit initializers keep the whole section initialized (IAR Be006). */
CY_SECTION(".cy_socmem_data") static uint64_t stlHpdma_dataDst0[8] = { 0 };
CY_SECTION(".cy_socmem_data") static uint8_t stlHpdma_dataDst1[66] = { 0 };
#else /* if defined (ENABLE_CM55_DATA_CACHE) || (CY_CPU_CORTEX_M55) */
static const uint64_t stlHpdma_dataSrc0[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
static const uint8_t stlHpdma_dataSrc1[66] =
{
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff,
    0x00, 0x00, 0xff
};

static uint64_t stlHpdma_dataDst0[8];
static uint8_t stlHpdma_dataDst1[66];
#endif /* if defined (ENABLE_CM55_DATA_CACHE) || (CY_CPU_CORTEX_M55) */

/* HPDMA (AXIDMAC) descriptors dedicated to this self test. SAXI_DMAC's
 * descriptor-fetch engine is a system AXI bus master and cannot reach
 * CM55's default local/internal RAM (.bss) - place descriptors in SOCMEM
 * (.cy_socmem_data), which is reachable from the system bus, whenever this
 * test runs on CM55.
 *
 * CH.CURR's PTR field truncates the low 3 address bits, requiring 8-byte
 * alignment - CY_ALIGN(8) is required in both cases; the linker does not
 * guarantee this for a struct on its own. */
#if defined (ENABLE_CM55_DATA_CACHE) || (CY_CPU_CORTEX_M55)
CY_SECTION(".cy_socmem_data") CY_ALIGN(8) static cy_stc_axidmac_descriptor_t stlHpdma_descriptor0 = { 0 };
CY_SECTION(".cy_socmem_data") CY_ALIGN(8) static cy_stc_axidmac_descriptor_t stlHpdma_descriptor1 = { 0 };
#else /* if defined (ENABLE_CM55_DATA_CACHE) || (CY_CPU_CORTEX_M55) */
CY_ALIGN(8) static cy_stc_axidmac_descriptor_t stlHpdma_descriptor0;
CY_ALIGN(8) static cy_stc_axidmac_descriptor_t stlHpdma_descriptor1;
#endif /* if defined (ENABLE_CM55_DATA_CACHE) || (CY_CPU_CORTEX_M55) */

/* Descriptor 0: zero-fill destination0 (the 8 x uint64_t = 64-byte,
 * 8-byte-aligned buffer above, sized/aligned to exercise HPDMA's full
 * 64-bit AXI datapath), then chain into descriptor 1. */
static const cy_stc_axidmac_descriptor_config_t stlHpdma_des0Config =
{
    .retrigger      = CY_AXIDMAC_RETRIG_IM,
    /* Only a single SW trigger is issued for the whole chain
     * (Cy_AXIDMAC_Channel_SetSwTrigger(), once), so interruptType/
     * triggerOutType/triggerInType must be DESCR_CHAIN (not DESCR) -
     * otherwise only descriptor0 executes its data transfer and
     * descriptor1 stalls forever waiting for a second trigger that never
     * arrives. */
    .interruptType  = CY_AXIDMAC_DESCR_CHAIN,
    .triggerOutType = CY_AXIDMAC_DESCR_CHAIN,
    .channelState   = CY_AXIDMAC_CHANNEL_ENABLED,
    .triggerInType  = CY_AXIDMAC_DESCR_CHAIN,
    .dataPrefetch   = true,
    .descriptorType = CY_AXIDMAC_1D_MEMORY_COPY,
    .srcAddress     = NULL,   /* overwritten by SelfTest_HPDMA() */
    .dstAddress     = NULL,   /* overwritten by SelfTest_HPDMA() */
    .mCount         = 64UL,   /* the 8 x uint64_t destination0 block above */
    .srcXincrement  = 0,
    .dstXincrement  = 0,
    .xCount         = 1UL,
    .srcYincrement  = 0,
    .dstYincrement  = 0,
    .yCount         = 1UL,
    .nextDescriptor = &stlHpdma_descriptor1,
};

/* Descriptor 1: copy the 66-byte 00 00 ff ... pattern into destination1,
 * then end the chain. */
static const cy_stc_axidmac_descriptor_config_t stlHpdma_des1Config =
{
    .retrigger      = CY_AXIDMAC_RETRIG_IM,
    .interruptType  = CY_AXIDMAC_DESCR_CHAIN,
    .triggerOutType = CY_AXIDMAC_DESCR_CHAIN,
    .channelState   = CY_AXIDMAC_CHANNEL_DISABLED,
    .triggerInType  = CY_AXIDMAC_DESCR_CHAIN,
    .dataPrefetch   = true,
    .descriptorType = CY_AXIDMAC_1D_MEMORY_COPY,
    .srcAddress     = NULL,   /* overwritten by SelfTest_HPDMA() */
    .dstAddress     = NULL,   /* overwritten by SelfTest_HPDMA() */
    .mCount         = 66UL,   /* 66-byte destination1 block */
    .srcXincrement  = 0,
    .dstXincrement  = 0,
    .xCount         = 1UL,
    .srcYincrement  = 0,
    .dstYincrement  = 0,
    .yCount         = 1UL,
    .nextDescriptor = NULL,
};

static const cy_stc_axidmac_channel_config_t stlHpdma_channelConfig =
{
    .descriptor = &stlHpdma_descriptor0,
    .priority   = 3UL,
    .enable     = false,
    .bufferable = true,
};


/*******************************************************************************
* Private Types
*******************************************************************************/

/** Structure to hold a channel's saved HW configuration for restore after the
 *  test. This lets SelfTest_HPDMA() run on a channel the caller has already
 *  configured (descriptor, interrupt mask) but left idle/disabled, without
 *  permanently disturbing that configuration. It does NOT make it safe to
 *  call on a channel with an in-flight transfer - see SelfTest_HPDMA.h. */
typedef struct
{
    uint32_t chCtl;                          /* Raw CH_CTL (priority/enable/bufferable/NS/PC bits) */
    cy_stc_axidmac_descriptor_t* descriptor; /* Descriptor the channel pointed to (CH_CURR) */
    uint32_t interruptMask;                  /* CH_INTR_MASK */
} stc_hpdma_saved_channel_state_t;

/*******************************************************************************
* Static Function Prototypes
*******************************************************************************/
static void HPDMA_SaveChannelState(AXI_DMAC_Type* base, uint32_t channel,
                                   stc_hpdma_saved_channel_state_t* state);

static void HPDMA_RestoreChannelState(AXI_DMAC_Type* base, uint32_t channel,
                                      const stc_hpdma_saved_channel_state_t* state);


/*******************************************************************************
* Function Name: HPDMA_SaveChannelState
****************************************************************************//**
*
* Saves the current HW configuration of the given AXIDMAC channel so it can be
* restored once the self test completes.
*
* \param base     Pointer to the hardware AXIDMAC block
* \param channel  Channel number
* \param state    Pointer to structure where the state will be saved
*
*******************************************************************************/
static void HPDMA_SaveChannelState(AXI_DMAC_Type* base, uint32_t channel,
                                   stc_hpdma_saved_channel_state_t* state)
{
    state->chCtl = AXIDMAC_CH_CTL(base, channel);
    state->descriptor = Cy_AXIDMAC_Channel_GetCurrentDescriptor(base, channel);
    state->interruptMask = Cy_AXIDMAC_Channel_GetInterruptMask(base, channel);
}


/*******************************************************************************
* Function Name: HPDMA_RestoreChannelState
****************************************************************************//**
*
* Restores a previously saved AXIDMAC channel configuration, renewing the
* caller's own channel setup after the self test has reprogrammed it.
*
* \param base     Pointer to the hardware AXIDMAC block
* \param channel  Channel number
* \param state    Pointer to structure holding the previously saved state
*
*******************************************************************************/
static void HPDMA_RestoreChannelState(AXI_DMAC_Type* base, uint32_t channel,
                                      const stc_hpdma_saved_channel_state_t* state)
{
    /* Disable first - CH_CTL's ENABLED bit is renewed below as part of the
     * saved value, and CURR is only guaranteed to take effect on a channel
     * that isn't actively running. */
    Cy_AXIDMAC_Channel_Disable(base, channel);
    Cy_AXIDMAC_Channel_SetDescriptor(base, channel, state->descriptor);
    Cy_AXIDMAC_Channel_SetInterruptMask(base, channel, state->interruptMask);
    AXIDMAC_CH_CTL(base, channel) = state->chCtl;
}


/*******************************************************************************
* Function Name: SelfTest_HPDMA
****************************************************************************//**
*
* This function performs the HPDMA channel test routine by transferring data
* between data arrays using the HPDMA (AXIDMAC) block and verifying if the
* destination block contains the expected data pattern.
*
* See SelfTest_HPDMA.h for the full procedure description.
*
* \return
*  0 - Test passed <br>
*  1 - Test failed
*  9 - Uncomplience with requirements for test
*
*******************************************************************************/
uint8_t SelfTest_HPDMA(AXI_DMAC_Type* base, uint32_t channel)
{
    uint8_t ret = ERROR_BAD_PARAM;
    uint32_t interruptStatus;
    uint32_t guardCnt = 0UL;
    cy_en_axidmac_status_t axidmacStatus = CY_AXIDMAC_SUCCESS;
    stc_hpdma_saved_channel_state_t savedState;

    /* The channel must be idle (not enabled) before this test may reprogram
     * it - there is no way to safely pause/resume an in-flight AXIDMAC
     * transfer, so an actively-enabled channel is refused outright rather
     * than disturbed. Likewise, an already-pending, unserviced completion/
     * error interrupt means the caller has essential data/state on this
     * channel that clearing or ignoring it here could lose - such a channel
     * is refused outright (ERROR_BAD_PARAM), left completely untouched,
     * rather than having its pending interrupt silently discarded. See the
     * \note in SelfTest_HPDMA.h. */
    if ((base != NULL) && (channel < CY_AXIDMAC_CH_NR) && (0UL == Cy_AXIDMAC_Channel_GetStatus(base, channel)) &&
        (0UL == Cy_AXIDMAC_Channel_GetInterruptStatus(base, channel)))
    {
        ret = ERROR_STATUS;

        /* Save the channel's current (idle) configuration before this test
         * reprograms it, so a channel the caller has configured for its own
         * future transfers (but has not yet enabled) can be renewed to its
         * prior setup once the test completes. */
        HPDMA_SaveChannelState(base, channel, &savedState);

        (void)memset(stlHpdma_dataDst0, 0xAA, sizeof(stlHpdma_dataDst0));
        (void)memset(stlHpdma_dataDst1, 0, sizeof(stlHpdma_dataDst1));

        /* Init Descriptors */
        axidmacStatus = Cy_AXIDMAC_Descriptor_Init(&stlHpdma_descriptor0, &stlHpdma_des0Config);
        if (CY_AXIDMAC_SUCCESS == axidmacStatus)
        {
            axidmacStatus = Cy_AXIDMAC_Descriptor_Init(&stlHpdma_descriptor1, &stlHpdma_des1Config);
        }

        if (CY_AXIDMAC_SUCCESS == axidmacStatus)
        {
            /* Set source and dest address */
            /* Descriptor 0 */
            Cy_AXIDMAC_Descriptor_SetSrcAddress(&stlHpdma_descriptor0, stlHpdma_dataSrc0);
            Cy_AXIDMAC_Descriptor_SetDstAddress(&stlHpdma_descriptor0, stlHpdma_dataDst0);
            /* Descriptor 1 (chained after descriptor0 via stlHpdma_des0Config.nextDescriptor) */
            Cy_AXIDMAC_Descriptor_SetSrcAddress(&stlHpdma_descriptor1, stlHpdma_dataSrc1);
            Cy_AXIDMAC_Descriptor_SetDstAddress(&stlHpdma_descriptor1, stlHpdma_dataDst1);

            Cy_AXIDMAC_Enable(base);

            axidmacStatus = Cy_AXIDMAC_Channel_Init(base, channel, &stlHpdma_channelConfig);
        }

        if (CY_AXIDMAC_SUCCESS == axidmacStatus)
        {
            /* CM55's startup code enables D-Cache unconditionally (independent of
             * ENABLE_CM55_DATA_CACHE, which only used to gate this test's own cache
             * maintenance calls) - clean the descriptors AND the source/destination
             * data buffers now, right before Cy_AXIDMAC_Channel_Enable(), or the DMA
             * engine (a separate bus master that does not snoop the CPU's cache) may
             * read stale/uncommitted data from SOCMEM and fault with
             * CY_AXIDMAC_INTR_SRC_BUS_ERROR / CY_AXIDMAC_INTR_DST_BUS_ERROR. */
            #if defined (ENABLE_CM55_DATA_CACHE) || (CY_CPU_CORTEX_M55)
            SCB_CleanDCache_by_Addr(&stlHpdma_descriptor0, (int32_t)sizeof(cy_stc_axidmac_descriptor_t));
            SCB_CleanDCache_by_Addr(&stlHpdma_descriptor1, (int32_t)sizeof(cy_stc_axidmac_descriptor_t));
            SCB_CleanDCache_by_Addr((void*)stlHpdma_dataSrc0, (int32_t)sizeof(stlHpdma_dataSrc0));
            SCB_CleanDCache_by_Addr((void*)stlHpdma_dataSrc1, (int32_t)sizeof(stlHpdma_dataSrc1));
            SCB_CleanDCache_by_Addr((void*)stlHpdma_dataDst0, (int32_t)sizeof(stlHpdma_dataDst0));
            SCB_CleanDCache_by_Addr((void*)stlHpdma_dataDst1, (int32_t)sizeof(stlHpdma_dataDst1));
            #endif

            /* Cy_AXIDMAC_Channel_Init() always programs CH_CTL.NS = 0 (Secure), since
             * cy_stc_axidmac_channel_config_t has no security/protection-context field.
             * When this self test is called from a Non-Secure application, the channel's
             * AXI transactions must be tagged Non-Secure (CH_CTL.NS = 1) to reach this
             * caller's (Non-Secure) source/destination buffers - otherwise the memory
             * protection unit rejects the transfer with CY_AXIDMAC_INTR_SRC_BUS_ERROR /
             * CY_AXIDMAC_INTR_DST_BUS_ERROR. */
            #if defined (HPDMA_SELFTEST_NON_SECURE_CALLER)
            AXIDMAC_CH_CTL(base, channel) |= AXI_DMAC_CH_CTL_NS_Msk;
            #endif /* if defined (HPDMA_SELFTEST_NON_SECURE_CALLER) */

            Cy_AXIDMAC_Channel_SetInterruptMask(base, channel, CY_AXIDMAC_INTR_COMPLETION);
            Cy_AXIDMAC_Channel_Enable(base, channel);

            /* HPDMA (AXIDMAC) has its own per-channel SW trigger - unlike DMAC, no
             * Trigger Multiplexer hop (Cy_TrigMux_SwTrigger) is needed to kick off
             * the transfer. */
            Cy_AXIDMAC_Channel_SetSwTrigger(base, channel);

            /* Wait for HPDMA transfer completion with timeout */
            do
            {
                Cy_SysLib_DelayUs(1u);
                guardCnt++;
                interruptStatus = Cy_AXIDMAC_Channel_GetInterruptStatus(base, channel);
            } while ((0UL == (interruptStatus & CY_AXIDMAC_INTR_COMPLETION)) &&
                     (SELFTEST_HPDMA_TIMEOUT > guardCnt));

            #if defined (ENABLE_CM55_DATA_CACHE) || (CY_CPU_CORTEX_M55)
            SCB_InvalidateDCache_by_Addr(&stlHpdma_descriptor0, (int32_t)sizeof(cy_stc_axidmac_descriptor_t));
            SCB_InvalidateDCache_by_Addr(&stlHpdma_descriptor1, (int32_t)sizeof(cy_stc_axidmac_descriptor_t));
            SCB_InvalidateDCache_by_Addr((void*)stlHpdma_dataDst0, (int32_t)sizeof(stlHpdma_dataDst0));
            SCB_InvalidateDCache_by_Addr((void*)stlHpdma_dataDst1, (int32_t)sizeof(stlHpdma_dataDst1));
            #endif

            Cy_AXIDMAC_Channel_ClearInterrupt(base, channel, CY_AXIDMAC_INTR_COMPLETION);

            /* Check completion directly rather than inferring it from guardCnt.
             * A completion detected on the very last allowed polling iteration
             * makes guardCnt equal to SELFTEST_HPDMA_TIMEOUT (the loop exits
             * because the completion bit is set, not because of the guardCnt
             * clause) - "SELFTEST_HPDMA_TIMEOUT > guardCnt" would then be false
             * and misreport a real completion as a timeout. */
            if (0UL != (interruptStatus & CY_AXIDMAC_INTR_COMPLETION))
            {
                int32_t cmpRes;

                #if (ERROR_IN_HPDMA == 1u)
                stlHpdma_dataDst0[0] = 1;
                #endif /* End (ERROR_IN_HPDMA == 1u) */

                cmpRes = memcmp(stlHpdma_dataSrc0, stlHpdma_dataDst0, sizeof(stlHpdma_dataDst0));
                if (cmpRes == 0)
                {
                    cmpRes = memcmp(stlHpdma_dataSrc1, stlHpdma_dataDst1, sizeof(stlHpdma_dataDst1));
                    if (cmpRes == 0)
                    {
                        ret = OK_STATUS;
                    }
                }
            }
        }

        /* Renew the channel's configuration as it was before the test ran. */
        HPDMA_RestoreChannelState(base, channel, &savedState);
    }

    return ret;
}


#endif /* defined(CY_IP_MXSAXIDMAC) */
/* [] END OF FILE */
