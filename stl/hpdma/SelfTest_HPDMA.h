/*******************************************************************************
* File Name: SelfTest_HPDMA.h
*
* Description:
* This file provides constants and parameter values used for HPDMA self
* tests.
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
/**
 * \defgroup group_hpdma HPDMA (HPDMA STL module)
 * \{
 *
 * The HPDMA test performs tests on the High-Performance (AXI) DMA Controller
 * using a fixed size HPDMA transfer.
 *
 * \section group_hpdma_more_information More Information
 *
 * This test verifies the HPDMA data transfer functionality and its integrity.
 * The HPDMA block is the PDL AXIDMAC driver (`cy_axidmac.h`, `CY_IP_MXSAXIDMAC`),
 * the high-throughput AXI-based DMA controller available on devices such as
 * PSE84. Refer to SelfTest_HPDMA() function description for details.
 *
 *
 * \defgroup group_hpdma_macros Macros
 * \defgroup group_hpdma_functions Functions
 */

#if !defined(SELFTEST_HPDMA_H)
    #define SELFTEST_HPDMA_H

#include "cy_pdl.h"
#include "SelfTest_common.h"

#if defined(CY_IP_MXSAXIDMAC) || defined (CY_DOXYGEN)

/***************************************
* Function Prototypes
***************************************/

/**
 * \addtogroup group_hpdma_functions
 * \{
 */

/*******************************************************************************
* Function Name: SelfTest_HPDMA
****************************************************************************//**
*
* Performs the HPDMA (AXIDMAC) channel test by using DMA transfers to write
* and verify known patterns in destination buffers: <br>
* 1) A 64-byte, 8-byte-aligned block is zeroed via a 64-bit-wide transfer from
*    an all-zero source, then verified to be all 0 (exercises the full
*    64-bit AXI datapath). <br>
* 2) A 66-byte block is filled via an 8-bit transfer (increment 1) with the
*    00 00 ff pattern, then verified to match. <br>
*
* Unlike \ref SelfTest_DMAC(), the HPDMA (AXIDMAC) channel is started using its
* own built-in software trigger (\c Cy_AXIDMAC_Channel_SetSwTrigger()) - no
* Trigger Multiplexer routing is required.
*
* \param base
* The pointer to the hardware HPDMA (AXIDMAC) block, e.g. SAXI_DMAC.
* \param channel
* The channel number.
*
* \note
* Applicable only for devices with the AXIDMAC ("HPDMA") IP, such as PSOC Edge E84.
* Uses its own dedicated descriptors and buffers, allocated in AXI-accessible
* memory (e.g. `CY_SECTION(".cy_socmem_data")` when not using CM55 DTCM) and
* 8-byte aligned as required by the channel's current-descriptor pointer
* register.
*
* \note
* \p channel must be idle (not enabled) and have no pending, unserviced
* completion/error interrupt when called - the AXIDMAC PDL cannot pause/
* resume an in-flight transfer, and silently clearing a pending interrupt
* could lose essential data/state the caller has not yet had a chance to
* read. If \p base is NULL, \p channel is out of range, the channel is
* enabled, or it has a pending interrupt, it is left completely untouched
* and \ref ERROR_BAD_PARAM is returned immediately. Otherwise, the channel's
* own configuration (CH_CTL, current descriptor pointer, interrupt mask) is
* saved before the test reprograms it and restored afterward, so \p channel
* may be one the caller has already configured (but not yet enabled) for its
* own future use.
*
* \return
*  \ref OK_STATUS (0) - Test passed <br>
*  \ref ERROR_STATUS (1) - Test failed <br>
*  \ref ERROR_BAD_PARAM (9) - Invalid \p base or \p channel, \p channel was
*  currently enabled, or \p channel had a pending interrupt <br>
*
*******************************************************************************/
uint8_t SelfTest_HPDMA(AXI_DMAC_Type* base, uint32_t channel);

#endif /* defined(CY_IP_MXSAXIDMAC) || defined (CY_DOXYGEN) */

/** \} group_hpdma_functions */

/** \} group_hpdma */
#endif /* if !defined(SELFTEST_HPDMA_H) */
/* [] END OF FILE */
