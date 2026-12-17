/*******************************************************************************
* File Name: SelfTest_CPU_Instructions.c
*
* Description:
*  This file provides the source code for the CPU instructions self tests.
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

#include "SelfTest_CPU_Instructions.h"

/*******************************************************************************
 * Function Name: SelfTest_CPU_Instructions
 *******************************************************************************
 *
 * Summary:
 *  This function dispatches to the toolchain-specific self-test, which checks
 *  representative arithmetic, logical, shift, compare, and bit-manipulation
 *  instructions, including condition flags.
 *
 * Parameters:
 *  None.
 *
 * Return:
 *  Result of test:  "0" - pass test; "1" - fail test.
 *
 ******************************************************************************/
uint8_t SelfTest_CPU_Instructions(void)
{
    uint8_t ret;
    uint32_t savedPrimask = __get_PRIMASK();

    /* Disable global interrupts while testing CPU instructions. */
    __disable_irq();

    #if (defined(__ARMCC_VERSION) || defined(__CC_ARM))
    ret = SelfTest_CPU_Instructions_ARM();
    #elif defined(__clang__)
    ret = SelfTest_CPU_Instructions_LLVM();
    #elif defined(__GNUC__)
    ret = SelfTest_CPU_Instructions_GCC();
    #elif defined(__ICCARM__)
    ret = SelfTest_CPU_Instructions_IAR();
    #else
    ret = ERROR_STATUS;
    #endif

    /* Restore the caller's interrupt-enable state. */
    __set_PRIMASK(savedPrimask);

    return ret;
}


/* [] END OF FILE */
