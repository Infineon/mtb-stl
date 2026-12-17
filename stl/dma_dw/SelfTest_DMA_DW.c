/*******************************************************************************
* File Name: SelfTest_DMA_DW.c
*
* Description:
*  This file provides the source code for DMAC Self Tests.
*
*******************************************************************************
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
*******************************************************************************/
#include "cy_pdl.h"

#if (defined (CY_IP_M4CPUSS_DMA) || defined (CY_IP_MXDW) || defined (CY_IP_M7CPUSS_DMA))
#include "SelfTest_DMA_DW.h"

#if defined(SELFTEST_PSE8X_FAMILY)
/** Structure to hold a channel's saved HW configuration for restore after the
 *  test. This lets SelfTest_DMA_DW() run on a channel the caller has already
 *  configured (but left idle/disabled), without permanently disturbing that
 *  configuration. */
typedef struct
{
    uint32_t chCtl;                           /* Raw CH_CTL (priority/enable/etc.) */
    uint32_t chIdx;                           /* Raw CH_IDX (x/y loop indices) */
    cy_stc_dma_descriptor_t* descriptor;      /* Descriptor pointer from CH_CURR */
    uint32_t interruptMask;                   /* CH_INTR_MASK */
} stc_dma_dw_saved_channel_state_t;

static void STL_DMA_DW_SaveChannelState(DW_Type* base, uint32_t channel,
                                        stc_dma_dw_saved_channel_state_t* state)
{
    state->chCtl = DW_CH_CTL(base, channel);
    state->chIdx = DW_CH_IDX(base, channel);
    state->descriptor = Cy_DMA_Channel_GetCurrentDescriptor(base, channel);
    state->interruptMask = Cy_DMA_Channel_GetInterruptMask(base, channel);
}


static void STL_DMA_DW_RestoreChannelState(DW_Type* base, uint32_t channel,
                                           const stc_dma_dw_saved_channel_state_t* state)
{
    /* Disable first so descriptor/index restore applies to an idle channel. */
    Cy_DMA_Channel_Disable(base, channel);
    Cy_DMA_Channel_SetDescriptor(base, channel, state->descriptor);
    DW_CH_IDX(base, channel) = state->chIdx;
    Cy_DMA_Channel_SetInterruptMask(base, channel, state->interruptMask);
    DW_CH_CTL(base, channel) = state->chCtl;
}


static cy_stc_dma_descriptor_t descriptor0_base;
static cy_stc_dma_descriptor_t descriptor1_base;

static const cy_stc_dma_descriptor_config_t des0_config_base =
{
    .retrigger       = CY_DMA_RETRIG_IM,
    .interruptType   = CY_DMA_1ELEMENT,
    .triggerOutType  = CY_DMA_1ELEMENT,
    .channelState    = CY_DMA_CHANNEL_ENABLED,
    .triggerInType   = CY_DMA_DESCR_CHAIN,
    .dataSize        = CY_DMA_WORD,
    .srcTransferSize = CY_DMA_TRANSFER_SIZE_WORD,
    .dstTransferSize = CY_DMA_TRANSFER_SIZE_WORD,
    .descriptorType  = CY_DMA_1D_TRANSFER,
    .srcAddress      = NULL,
    .dstAddress      = NULL,
    .srcXincrement   = 1,
    .dstXincrement   = 1,
    .xCount          = 16,
    .srcYincrement   = 0,
    .dstYincrement   = 0,
    .yCount          = 1,
    .nextDescriptor  = &descriptor1_base,
};

static const cy_stc_dma_descriptor_config_t des1_config_base =
{
    .retrigger       = CY_DMA_RETRIG_IM,
    .interruptType   = CY_DMA_1ELEMENT,
    .triggerOutType  = CY_DMA_1ELEMENT,
    .channelState    = CY_DMA_CHANNEL_ENABLED,
    .triggerInType   = CY_DMA_DESCR_CHAIN,
    .dataSize        = CY_DMA_BYTE,
    .srcTransferSize = CY_DMA_TRANSFER_SIZE_DATA,
    .dstTransferSize = CY_DMA_TRANSFER_SIZE_DATA,
    .descriptorType  = CY_DMA_2D_TRANSFER,
    .srcAddress      = NULL,
    .dstAddress      = NULL,
    .srcXincrement   = 1,
    .dstXincrement   = 1,
    .xCount          = 3,
    .srcYincrement   = 3,
    .dstYincrement   = 3,
    .yCount          = 22,
    .nextDescriptor  = NULL,
};

static const cy_stc_dma_channel_config_t channelConfig_base =
{
    .descriptor  = &descriptor0_base,
    .preemptable = false,
    .priority    = 3,
    .enable      = false,
    .bufferable  = false,
};

static cy_stc_dma_descriptor_t* descriptor0 = &descriptor0_base;
static cy_stc_dma_descriptor_t* descriptor1 = &descriptor1_base;
static const cy_stc_dma_descriptor_config_t* des0_config = &des0_config_base;
static const cy_stc_dma_descriptor_config_t* des1_config = &des1_config_base;
static cy_stc_dma_channel_config_t const* channelConfig = &channelConfig_base;

#endif /* if defined(SELFTEST_PSE8X_FAMILY) */

#ifndef ERRORINJECTION_H
#define ERRORINJECTION_H
#include "SelfTest_ErrorInjection.h"

#if (CY_CPU_CORTEX_M7) && defined (ENABLE_CM7_DATA_CACHE)
CY_SECTION_SHAREDMEM static uint32_t stlDmaDw_dataSrc0[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
CY_SECTION_SHAREDMEM static uint8_t stlDmaDw_dataSrc1[66] =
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

CY_SECTION_SHAREDMEM static uint32_t stlDmaDw_dataDst0[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
CY_SECTION_SHAREDMEM static uint8_t stlDmaDw_dataDst1[66] =
{
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00
};

#else /* if (CY_CPU_CORTEX_M7) && defined (ENABLE_CM7_DATA_CACHE) */
static uint32_t stlDmaDw_dataSrc0[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static uint8_t stlDmaDw_dataSrc1[66] =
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

static uint32_t stlDmaDw_dataDst0[16];
static uint8_t stlDmaDw_dataDst1[66];
#endif /* if (CY_CPU_CORTEX_M7) && defined (ENABLE_CM7_DATA_CACHE) */

#if !defined(SELFTEST_PSE8X_FAMILY)
uint8_t SelfTest_DMA_DW(DW_Type* base,
                        uint32_t channel,
                        cy_stc_dma_descriptor_t* descriptor0,
                        cy_stc_dma_descriptor_t* descriptor1,
                        const cy_stc_dma_descriptor_config_t* des0_config,
                        const cy_stc_dma_descriptor_config_t* des1_config,
                        cy_stc_dma_channel_config_t const* channelConfig,
                        uint32_t trigLine)
#else /* if !defined(SELFTEST_PSE8X_FAMILY) */
uint8_t SelfTest_DMA_DW(DW_Type* base, uint32_t channel)
#endif /* if !defined(SELFTEST_PSE8X_FAMILY) */
{
    uint8_t ret = ERROR_STATUS;
    uint32_t interruptStatus = 0UL;
    uint32_t guardCnt = 0UL;
    cy_en_dma_status_t dmaStatus = CY_DMA_SUCCESS;
    #if !defined(SELFTEST_PSE8X_FAMILY)
    cy_en_trigmux_status_t trigStatus = CY_TRIGMUX_SUCCESS;
    #endif

    #if defined(SELFTEST_PSE8X_FAMILY)
    if (!CY_DMA_IS_CH_NR_VALID(base, channel))
    {
        return ERROR_BAD_PARAM;
    }

    if (Cy_DMA_Channel_IsEnabled(base, channel) || (0UL != Cy_DMA_Channel_GetInterruptStatus(base, channel)))
    {
        return ERROR_BAD_PARAM;
    }

    stc_dma_dw_saved_channel_state_t savedState;
    STL_DMA_DW_SaveChannelState(base, channel, &savedState);
    #endif /* if defined(SELFTEST_PSE8X_FAMILY) */

    (void)memset(stlDmaDw_dataDst0, 0xAA, sizeof(stlDmaDw_dataDst0));
    (void)memset(stlDmaDw_dataDst1, 0, sizeof(stlDmaDw_dataDst1));

    /* Init Descriptors */
    dmaStatus = Cy_DMA_Descriptor_Init(descriptor0, des0_config);
    if (CY_DMA_SUCCESS == dmaStatus)
    {
        dmaStatus = Cy_DMA_Descriptor_Init(descriptor1, des1_config);
    }

    if (CY_DMA_SUCCESS == dmaStatus)
    {
        #if (ERROR_IN_DMA_DW == 0u)
        /* Set source and dest address */
        /* Descriptor 0 */
        Cy_DMA_Descriptor_SetSrcAddress(descriptor0, stlDmaDw_dataSrc0);
        Cy_DMA_Descriptor_SetDstAddress(descriptor0, stlDmaDw_dataDst0);
        /* Descriptor 1 */
        Cy_DMA_Descriptor_SetSrcAddress(descriptor1, stlDmaDw_dataSrc1);
        Cy_DMA_Descriptor_SetDstAddress(descriptor1, stlDmaDw_dataDst1);
        #endif /* End (ERROR_IN_DMA_DW == 0) */

        #if (CY_CPU_CORTEX_M7) && defined (ENABLE_CM7_DATA_CACHE)
        SCB_CleanDCache_by_Addr(descriptor0, (int32_t)sizeof(cy_stc_dmac_descriptor_t));
        SCB_CleanDCache_by_Addr(descriptor1, (int32_t)sizeof(cy_stc_dmac_descriptor_t));
        #endif

        dmaStatus = Cy_DMA_Channel_Init(base, channel, channelConfig);
    }

    if (CY_DMA_SUCCESS == dmaStatus)
    {
        #if defined(SELFTEST_PSE8X_FAMILY)
        Cy_DMA_Channel_ClearInterrupt(base, channel);
        #endif
        Cy_DMA_Channel_Enable(base, channel);
        Cy_DMA_Enable(base);

        #if defined(SELFTEST_PSE8X_FAMILY)
        Cy_DMA_Channel_SetSWTrigger(base, channel);
        #else
        trigStatus = Cy_TrigMux_SwTrigger((uint32_t)trigLine, CY_TRIGGER_TWO_CYCLES);
        #endif
    }

    #if defined(SELFTEST_PSE8X_FAMILY)
    if (CY_DMA_SUCCESS == dmaStatus)
    #else
    if ((CY_DMA_SUCCESS == dmaStatus) && (CY_TRIGMUX_SUCCESS == trigStatus))
    #endif
    {
        do
        {
            Cy_SysLib_DelayUs(1u);
            guardCnt++;
            interruptStatus = Cy_DMA_Channel_GetInterruptStatus(base, channel);
        } while ((interruptStatus == 0UL) && (SELFTEST_DMA_DW_TIMEOUT > guardCnt));

        #if (CY_CPU_CORTEX_M7) && defined (ENABLE_CM7_DATA_CACHE)
        SCB_InvalidateDCache_by_Addr(descriptor0, (int32_t)sizeof(cy_stc_dmac_descriptor_t));
        SCB_InvalidateDCache_by_Addr(descriptor1, (int32_t)sizeof(cy_stc_dmac_descriptor_t));
        #endif

        /* Check for timeout */
        if (SELFTEST_DMA_DW_TIMEOUT > guardCnt)
        {
            int32_t cmpRes;

            #if (ERROR_IN_DMA_DW == 1u)
            stlDmaDw_dataDst0[0] = 1;
            #endif /* End (ERROR_IN_DMA_DW == 1u) */
            Cy_SysLib_DelayUs(10u);
            cmpRes = memcmp(stlDmaDw_dataSrc0, stlDmaDw_dataDst0, sizeof(stlDmaDw_dataDst0));
            if (cmpRes == 0)
            {
                cmpRes = memcmp(stlDmaDw_dataSrc1, stlDmaDw_dataDst1, sizeof(stlDmaDw_dataDst1));
                if (cmpRes == 0)
                {
                    ret = OK_STATUS;
                }
            }

            #if defined(SELFTEST_PSE8X_FAMILY)
            Cy_DMA_Channel_ClearInterrupt(base, channel);
            #endif
        }
    }

    #if defined(SELFTEST_PSE8X_FAMILY)
    STL_DMA_DW_RestoreChannelState(base, channel, &savedState);
    #endif

    return ret;
}


#endif /* ifndef ERRORINJECTION_H */
#endif /* CY_IP_M4CPUSS_DMA || CY_IP_MXDW || CY_IP_M7CPUSS_DMA */

/* [] END OF FILE */
