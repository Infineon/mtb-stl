/*******************************************************************************
* File Name: SelfTest_MVE.c
*
* Description: This file contains functions to perform MVE block self test.
*
* Hardware Dependency:
*  PSOC Edge Device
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
#include "SelfTest_MVE.h"

/*******************************************************************************
 * Function Name: SelfTests_MVE
 *******************************************************************************
 *
 * Performs a self-test of the MVE (Helium) vector registers.
 *
 * This function runs a checkerboard pattern test on the MVE vector registers to
 * verify their integrity.
 * It is intended for use on ARMv8.1-M cores with MVE support.
 *
 * Parameters:
 *  None.
 *
 * Return:
 *  Result of test:  "0" - pass test; "1" - fail test.
 *
 ******************************************************************************/
uint8_t SelfTests_MVE(void)
{
    uint8_t ret;

    /* Enable global interrupts */
    __disable_irq();

    #if defined(__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE != 0)
    #if defined(__ARMCC_VERSION)
    ret = SelfTest_MVE_ARM();
    #elif defined(__clang__)
    ret = SelfTest_MVE_LLVM();
    #elif defined(__GNUC__)
    ret = SelfTest_MVE_GCC();
    #elif defined(__ICCARM__)
    ret = SelfTest_MVE_IAR();
    #else
    ret = ERROR_STATUS;
    #endif
    #else /* if defined(__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE != 0) */
    /* MVE not supported on this device */
    ret = ERROR_STATUS;
    #endif /* if defined(__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE != 0) */

    /* Enable global interrupts */
    __enable_irq();

    return ret;
}


/* [] END OF FILE */
