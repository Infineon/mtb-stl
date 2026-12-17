/*******************************************************************************
* File Name: SelfTest_PWM_Gatekill.h
*
* Description:
*  This file provides the constants and parameter values for the PWM
*  Gatekill self tests.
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
 * \defgroup group_pwm_gatekill PWM GateKill (PWM GateKill STL module)
 * \{
 *
 * The Gate Kill function suppresses PWM outputs in motor controllers and
 * power converters. These tests observe the counter, internal TCPWM outputs and
 * configured digital pad inputs; they do not measure hardware Kill latency.
 *
 * \section group_pwm_gatekill_more_information More Information
 *
 * SelfTest_PWM_GateKill() compares two counter values separated by 10 ms.
 * The application applies Kill before calling it. Equal values produce
 * OK_STATUS, but do not establish the cause of an unchanged counter.
 *
 * SelfTest_PWM_GateKill_Outputs() on devices with TCPWM v2 or later checks the expected
 * internal output levels, connected pad levels and stopped status after application-controlled Kill.
 * It requires the documented STOP_ON_KILL PWM profile.
 *
 * \defgroup group_pwm_gatekill_functions Functions
 */

#if !defined(SELFTEST_PWM_GATEKILL_H)
    #define SELFTEST_PWM_GATEKILL_H

#include "cy_pdl.h"
#include "SelfTest_common.h"

#if (defined(CY_IP_M0S8TCPWM) || defined(CY_IP_MXTCPWM) || defined(CY_DOXYGEN))
/***************************************
* Function Prototypes
***************************************/
/**
 * \addtogroup group_pwm_gatekill_functions
 * \{
 */

/*******************************************************************************
* Function Name: SelfTest_PWM_GateKill
****************************************************************************//**
*
* Compares two counter values with a 10 ms delay to check for an unchanged
* counter. The application must apply Kill before calling this function.
*
* \note This test only verifies that the TCPWM counter stopped between the two
* reads. It does not directly evaluate the actual pin or output state.
*
*
* \param base
* The pointer to a TCPWM instance. <br>
* \param cntNum
* The Counter instance number in the selected TCPWM.
*
*
* \return
*  \ref OK_STATUS (0) - Test passed <br>
*  \ref ERROR_STATUS (1) - Test failed <br>
*
*******************************************************************************/
uint8_t SelfTest_PWM_GateKill(TCPWM_Type* base, uint32_t cntNum);

#if (defined(CY_IP_MXTCPWM) && (CY_IP_MXTCPWM_VERSION >= 2U)) || defined(CY_DOXYGEN)
/** Expected HIGH level on the main PWM output; omit this bit for LOW. */
#define MTB_STL_PWM_LINE_OUT_HIGH       (1UL)
/** Expected HIGH level on the complementary PWM output; omit this bit for LOW. */
#define MTB_STL_PWM_LINE_COMPL_OUT_HIGH (2UL)

/** Physical PWM output pins used for digital pad readback. */
typedef struct
{
    /** Main PWM output port, or NULL to skip its pad readback. */
    GPIO_PRT_Type* linePort;
    /** Main output pin number; ignored when linePort is NULL. */
    uint32_t linePin;
    /** Complementary PWM output port, or NULL to skip its pad readback. */
    GPIO_PRT_Type* complPort;
    /** Complementary output pin number; ignored when complPort is NULL. */
    uint32_t complPin;
} stl_pwm_gatekill_pins_t;

/*******************************************************************************
* Function Name: SelfTest_PWM_GateKill_Outputs
****************************************************************************//**
*
* Checks stopped-counter stability, both internal PWM outputs and the specified
* digital pads after application-controlled Kill. Temporarily enables each pad's
* input buffer and restores its GPIO mode on every return. Output drive, HSIOM
* routing and PWM configuration are preserved. Kill and recovery remain application-controlled.
*
* Requires STOP_ON_KILL with immediateKill, a continuously active count clock
* of at least 100 kHz, and correctly routed pads when provided. Establish activity before
* Kill; confirm pad transitions when routing coverage is required. Exclusively
* own the tested resources and prevent concurrent GPIO port configuration updates.
*
* Allows 100 us of requested stop-polling delays, 10 us for settling, then checks
* 21 samples at 1 us delay steps. Outputs and pads must settle within that window.
* Requested delays total 30 to 130 us; register and interrupt overhead add to this.
* Only short GPIO configuration updates use local critical sections.
*
* \note Digital readback does not measure analog voltage or drive strength and
* can miss changes between samples. Software Kill does not test an external fault route.
* With no pins provided, only the counter and internal outputs are checked.
* Where CY_TCPWM_PWM_STATUS_KILL is available, Kill suppression must remain active.
*
* \param base
* Valid TCPWM instance address. Must not be NULL.
* \param cntNum
* Valid counter number, including its group offset.
* \param expectedLevels
* Expected levels (0 to 3) from the intended Kill configuration: bit 0 is main,
* bit 1 is complementary. Combine \ref MTB_STL_PWM_LINE_OUT_HIGH and
* \ref MTB_STL_PWM_LINE_COMPL_OUT_HIGH; zero means LOW/LOW.
* \param pins
* Optional GPIO descriptor. A NULL port skips that pad and ignores its pin number.
* NULL pins or both ports NULL selects internal-only verification without GPIO
* access. Both internal outputs are always checked.
*
* \return
* \ref OK_STATUS (0) - Test passed. <br>
* \ref ERROR_BAD_PARAM (9) - Invalid base, expected levels or a provided pin number. <br>
* \ref MTB_STL_ERROR_TIMEOUT (10) - Counter did not stop within the polling window. <br>
* \ref ERROR_STATUS (1) - Counter restarted/changed, an output/pad mismatched,
* or supported Kill status was inactive.
*
*******************************************************************************/
uint8_t SelfTest_PWM_GateKill_Outputs(TCPWM_Type* base, uint32_t cntNum,
                                      uint32_t expectedLevels, const stl_pwm_gatekill_pins_t* pins);
#endif /* (defined(CY_IP_MXTCPWM) && (CY_IP_MXTCPWM_VERSION >= 2U)) || defined(CY_DOXYGEN) */

/** \} group_pwm_gatekill_functions */

#endif /* (defined(CY_IP_M0S8TCPWM) || defined(CY_IP_MXTCPWM) || defined(CY_DOXYGEN)) */

#endif /* !defined(SELFTEST_PWM_GATEKILL_H) */

/** \} group_pwm_gatekill */
/* [] END OF FILE */
