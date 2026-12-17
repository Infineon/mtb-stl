/*******************************************************************************
* File Name: SelfTest_IPC.h
*
* Description:
*  This file provides constants and parameter values used for the IPC self
*  tests.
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
/**
 * \defgroup group_ipc IPC (IPC STL module)
 * \{
 *
 * This module performs a check on each free IPC channel with all free IPC interrupts.
 *      Procedure: <br>
 *      1) Acquire the IPC channel. <br>
 *      2) Write a message. <br>
 *      3) Acquire the notification event to a specify the IPC interrupt. <br>
 *      4) Read the written data in ISR. <br>
 *      5) Release a specific IPC channel from the locked state.
 *
 * \section group_ipc_more_information More Information
 *
 *      For PSOC6, the following channels and interrupts are checked:
 *      Free Channels    : 8 - 15
 *      Free Interrupts : 7 - 15
 *
 *      For XMC Dual CM7, the following channels and interrupts are checked:
 *      Free Channels   : 4 - 7
 *      Free Interrupts : 1 - 7
 *
 *
 * \defgroup group_ipc_functions Functions
 */


#if !defined(SELFTEST_IPC_H)
#define SELFTEST_IPC_H

#include "cy_pdl.h"
#include "SelfTest_common.h"

#if (((defined (CY_IP_M4CPUSS) || defined (CY_IP_M7CPUSS) || defined (CY_IP_MXIPC)) && \
    !defined(COMPONENT_PPCA_DEVICE)) || defined (CY_DOXYGEN))
/***************************************
* Function Prototypes
***************************************/
/**
 * \addtogroup group_ipc_functions
 * \{
 */

/*******************************************************************************
* Function Name: SelfTest_IPC
****************************************************************************//**
*
* This function performs a check on each free IPC channel with all free IPC interrupts.
*
* \note This API is not available on the PPCA CPU cores of PSOC Control C3 M8 devices.
*
* \return
*  \ref OK_STATUS (0) - Test passed <br>
*  \ref ERROR_STATUS (1) - Test failed <br>
*
*
*******************************************************************************/
uint8_t SelfTest_IPC(void);

/** \} group_ipc_functions */

/** \cond INTERNAL */
/***************************************
* Initial Parameter Constants
***************************************/
#define INT0_INDEX              0
#define INT1_INDEX              1
#define INT2_INDEX              2
#define INT3_INDEX              3
#define INT4_INDEX              4
#define INT5_INDEX              5
#define INT6_INDEX              6
#define INT7_INDEX              7
#define INT8_INDEX              8
#define INT9_INDEX              9
#define INT10_INDEX             10
#define INT11_INDEX             11
#define INT12_INDEX             12
#define INT13_INDEX             13
#define INT14_INDEX             14
#define INT15_INDEX             15



#define CH0_INDEX               0
#define CH1_INDEX               1
#define CH2_INDEX               2
#define CH3_INDEX               3
#define CH4_INDEX               4
#define CH5_INDEX               5
#define CH6_INDEX               6
#define CH7_INDEX               7
#define CH8_INDEX               8
#define CH9_INDEX               9
#define CH10_INDEX              10
#define CH11_INDEX              11
#define CH12_INDEX              12
#define CH13_INDEX              13
#define CH14_INDEX              14
#define CH15_INDEX              15


#define IPC_CH_0                CH0_INDEX
#define IPC_CH_1                CH1_INDEX
#define IPC_CH_2                CH2_INDEX
#define IPC_CH_3                CH3_INDEX
#define IPC_CH_4                CH4_INDEX
#define IPC_CH_5                CH5_INDEX
#define IPC_CH_6                CH6_INDEX
#define IPC_CH_7                CH7_INDEX
#define IPC_CH_8                CH8_INDEX
#define IPC_CH_9                CH9_INDEX
#define IPC_CH_10               CH10_INDEX
#define IPC_CH_11               CH11_INDEX
#define IPC_CH_12               CH12_INDEX
#define IPC_CH_13               CH13_INDEX
#define IPC_CH_14               CH14_INDEX
#define IPC_CH_15               CH15_INDEX


#define IPC_INT_0               INT0_INDEX
#define IPC_INT_1               INT1_INDEX
#define IPC_INT_2               INT2_INDEX
#define IPC_INT_3               INT3_INDEX
#define IPC_INT_4               INT4_INDEX
#define IPC_INT_5               INT5_INDEX
#define IPC_INT_6               INT6_INDEX
#define IPC_INT_7               INT7_INDEX
#define IPC_INT_8               INT8_INDEX
#define IPC_INT_9               INT9_INDEX
#define IPC_INT_10              INT10_INDEX
#define IPC_INT_11              INT11_INDEX
#define IPC_INT_12              INT12_INDEX
#define IPC_INT_13              INT13_INDEX
#define IPC_INT_14              INT14_INDEX
#define IPC_INT_15              INT15_INDEX


#define IPC_INT_NOTIFY_MASK(i)   ((uint32_t)0x1U << (uint32_t)(i))

#define IPC_INT_REL_MASK(i)      ((uint32_t)0x1U << (uint32_t)(i))

#define GET_IPC_CH_REL_MASK(i)   ((uint32_t)0x1U << (uint32_t)(i))

#define GET_IPC_CH_NOTIFY_MASK(i)         ((uint32_t)0x1U << (uint32_t)(i))



#define IPC_PRIORITY           (1u)      /* IPC1 interrupt priority */

#if defined (CY_IP_M33SYSCPUSS)
#if defined(CY_DEVICE_PSE84) && defined(COMPONENT_CM33)
#define IPC1_INTERRUPT          m33syscpuss_interrupts_ipc_dpslp_0_IRQn
#define IPC2_INTERRUPT          m33syscpuss_interrupts_ipc_dpslp_1_IRQn
#define IPC3_INTERRUPT          m33syscpuss_interrupts_ipc_dpslp_2_IRQn
#define IPC4_INTERRUPT          m33syscpuss_interrupts_ipc_dpslp_3_IRQn
#define IPC5_INTERRUPT          m33syscpuss_interrupts_ipc_dpslp_4_IRQn
#define IPC6_INTERRUPT          m33syscpuss_interrupts_ipc_dpslp_5_IRQn
#define IPC7_INTERRUPT          m33syscpuss_interrupts_ipc_dpslp_6_IRQn
#define IPC8_INTERRUPT          m33syscpuss_interrupts_ipc_dpslp_7_IRQn
#elif defined(CY_DEVICE_PSE84) && defined(COMPONENT_CM55)
#define IPC1_INTERRUPT          m55appcpuss_interrupts_ipc_dpslp_0_IRQn
#define IPC2_INTERRUPT          m55appcpuss_interrupts_ipc_dpslp_1_IRQn
#define IPC3_INTERRUPT          m55appcpuss_interrupts_ipc_dpslp_2_IRQn
#define IPC4_INTERRUPT          m55appcpuss_interrupts_ipc_dpslp_3_IRQn
#define IPC5_INTERRUPT          m55appcpuss_interrupts_ipc_dpslp_4_IRQn
#define IPC6_INTERRUPT          m55appcpuss_interrupts_ipc_dpslp_5_IRQn
#define IPC7_INTERRUPT          m55appcpuss_interrupts_ipc_dpslp_6_IRQn
#define IPC8_INTERRUPT          m55appcpuss_interrupts_ipc_dpslp_7_IRQn
#else /* if defined(CY_DEVICE_PSE84) && defined(COMPONENT_CM33) */
#define IPC1_INTERRUPT          cpuss_interrupts_ipc_dpslp_0_IRQn
#define IPC2_INTERRUPT          cpuss_interrupts_ipc_dpslp_1_IRQn
#endif /* defined(CY_IP_MXIPC) */
#if (CPUSS_IPC_IRQ_NR == 4U)
#define IPC3_INTERRUPT          cpuss_interrupts_ipc_dpslp_2_IRQn
#define IPC4_INTERRUPT          cpuss_interrupts_ipc_dpslp_3_IRQn
#endif /* if (CPUSS_IPC_IRQ_NR == 4U) */
#else /* if defined (CY_IP_M33SYSCPUSS)*/
#define IPC1_INTERRUPT          cpuss_interrupts_ipc_1_IRQn
#define IPC2_INTERRUPT          cpuss_interrupts_ipc_2_IRQn
#define IPC3_INTERRUPT          cpuss_interrupts_ipc_3_IRQn
#define IPC4_INTERRUPT          cpuss_interrupts_ipc_4_IRQn
#define IPC5_INTERRUPT          cpuss_interrupts_ipc_5_IRQn
#define IPC6_INTERRUPT          cpuss_interrupts_ipc_6_IRQn
#define IPC7_INTERRUPT          cpuss_interrupts_ipc_7_IRQn
#define IPC8_INTERRUPT          cpuss_interrupts_ipc_8_IRQn
#define IPC9_INTERRUPT          cpuss_interrupts_ipc_9_IRQn
#define IPC10_INTERRUPT         cpuss_interrupts_ipc_10_IRQn
#define IPC11_INTERRUPT         cpuss_interrupts_ipc_11_IRQn
#define IPC12_INTERRUPT         cpuss_interrupts_ipc_12_IRQn
#define IPC13_INTERRUPT         cpuss_interrupts_ipc_13_IRQn
#define IPC14_INTERRUPT         cpuss_interrupts_ipc_14_IRQn
#define IPC15_INTERRUPT         cpuss_interrupts_ipc_15_IRQn
#endif /* if defined (CY_IP_M33SYSCPUSS) */

/** \endcond */

#endif /* if (((CY_IP_M4CPUSS || CY_IP_M7CPUSS || CY_IP_MXIPC) && !COMPONENT_PPCA_DEVICE) || CY_DOXYGEN) */

/** \} group_ipc */
#endif /* End SELFTEST_IPC_H */
/* [] END OF FILE */
