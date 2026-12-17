/*******************************************************************************
* File Name: SelfTest_MVE_IAR.s
*
* Version: 1.0
*
* Description: This file contains functions to perform MVE block self test.
*
* Hardware Dependency:
*  PSoC Edge Device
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

    RSEG    DATA:DATA:NOROOT(2)

/* -------------------------------------------------------------------------- */
/* Data Patterns for Vector Register Tests                                    */
/* -------------------------------------------------------------------------- */
pattern_aaaa:
    DC32    0xAAAAAAAA, 0xAAAAAAAA, 0xAAAAAAAA, 0xAAAAAAAA
pattern_5555:
    DC32    0x55555555, 0x55555555, 0x55555555, 0x55555555

    RSEG    CODE:CODE:NOROOT(2)

    PUBLIC  SelfTest_MVE_IAR

#if defined(__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE != 0)

/*----------------------------------------------------------------------------------*/
/* SelfTest_MVE_IAR                                                                 */
/*----------------------------------------------------------------------------------*/
/*                                                                                  */
/* Summary:                                                                         */
/*   This function performs checkerboard test for all MVE                           */
/*                                                                                  */
/* Parameters:                                                                      */
/*   None.                                                                          */
/*                                                                                  */
/* Return:                                                                          */
/*  0 - No error                                                                    */
/*  Not 0 - Error detected                                                          */
/*                                                                                  */
/* Destroys:                                                                        */
/*   r0                                                                             */
/*----------------------------------------------------------------------------------*/
SelfTest_MVE_IAR:
    PUSH    {R4, R5, R6, LR}
    VPUSH   {D8-D9}     ; Q4 (D8-D9) is callee-saved (AAPCS)
    ; MVE vector register test (requires ARMv8.1-M with MVE)
    LDR     R4, =pattern_aaaa
    LDR     R5, =pattern_5555
    ; Load Q0 = {0xAAAAAAAA, ...}
    VLDRW.32 Q0, [R4]
    ; Load Q1 = {0x55555555, ...}
    VLDRW.32 Q1, [R5]
    ; Q2 = Q0 + Q1 = {0xFFFFFFFF, ...}
    VADD.I32 Q2, Q0, Q1
    ; Check Q2[0]
    VMOV    R6, S8
    CMP     R6, #0xFFFFFFFF
    BNE     test_mve_fail

    ; Q3 = Q0 EOR Q1 = {0xFFFFFFFF, ...}
    VEOR    Q3, Q0, Q1
    VMOV    R6, S12
    CMP     R6, #0xFFFFFFFF
    BNE     test_mve_fail

    ; Q4 = Q0 AND Q1 = {0x00000000, ...}
    VAND    Q4, Q0, Q1
    VMOV    R6, S16
    CMP     R6, #0x00000000
    BNE     test_mve_fail

    ; Success
    MOVS    R0, #0
    VPOP    {D8-D9}
    POP     {R4, R5, R6, PC}

test_mve_fail
    MOVS    R0, #1
    VPOP    {D8-D9}
    POP     {R4, R5, R6, PC}

#else

SelfTest_MVE_IAR:
    MOVS    R0, #1
    BX      LR

#endif

    END