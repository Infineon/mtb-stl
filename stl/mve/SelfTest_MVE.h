/*******************************************************************************
* File Name: SelfTest_MVE.h
*
* Description:
*  This file provides function prototypes, constants, and parameter values used
*  for the MVE block self tests.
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
/**
 * \defgroup group_mve MVE instructions (MVE STL module)
 * \{
 *
 * This group contains functions and macros for performing self-tests on the MVE (M-Profile Vector Extension) block.
 *
 * \section group_mve_more_information More Information
 *  These tests are designed to verify the integrity of the MVE vector registers.
 *
 * The following MVE vector instructions are tested:
 * - VLDRW.U32: Vector load (load 32-bit words into vector registers)
 * - VADD.I32:  Vector addition (add 32-bit integer vectors)
 * - VEOR:      Vector exclusive OR (bitwise XOR)
 * - VAND:      Vector AND (bitwise AND)
 * - VMOV:      Move vector element to core register
 *
 * \note The MVE self-test functions can only be executed on ARMv8.1-M cores or later, as only these cores support the
 * MVE (Helium) extension.
 *
 * \defgroup group_mve_functions Functions
 */

#if !defined(SELFTEST_MVE_H)
    #define SELFTEST_MVE_H
#include "SelfTest_common.h"
#include <string.h>



/***************************************
* Function Prototypes
***************************************/
/**
 * \addtogroup group_mve_functions
 * \{
 */

/*******************************************************************************
* Function Name: SelfTests_MVE
****************************************************************************//**
*
* Performs a self-test of the MVE (Helium) vector registers.
*
* This function runs a checkerboard pattern test on the MVE vector registers to verify their integrity.
* It is intended for use on ARMv8.1-M cores with MVE support.
*
* \note
* Do not call this function on cores or build configurations where MVE is not
* present and enabled. Use the CPU register self-test for scalar core register
* coverage when MVE registers are not part of the target architecture.
*
* \return
*  \ref OK_STATUS (0) - Test passed <br>
*  \ref ERROR_STATUS (1) - Test failed <br>
*
*******************************************************************************/
uint8_t SelfTests_MVE(void);


/** \} group_mve_functions */

/** \cond INTERNAL */
/***************************************
* Function Prototypes
***************************************/
uint8_t SelfTest_MVE_GCC(void);
uint8_t SelfTest_MVE_LLVM(void);
uint8_t SelfTest_MVE_IAR(void);
uint8_t SelfTest_MVE_ARM(void);
/** \endcond */


/** \} group_mve */

#endif /* SELFTEST_MVE_H */

/* [] END OF FILE */
