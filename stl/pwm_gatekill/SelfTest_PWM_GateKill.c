/*******************************************************************************
* File Name: SelfTest_PWM_GateKill.c
*
*
* Description:
*  This file provides the source code for the PWM Gatekill self tests.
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

#include "SelfTest_PWM_GateKill.h"
#include "SelfTest_ErrorInjection.h"

#if (defined(CY_IP_M0S8TCPWM) || defined(CY_IP_MXTCPWM))
uint8_t SelfTest_PWM_GateKill(TCPWM_Type* base, uint32_t cntNum)
{
    uint32_t pwm_count;
    uint32_t ref_pwm_count;

    ref_pwm_count = Cy_TCPWM_Counter_GetCounter(base, cntNum);

    Cy_SysLib_Delay(10);

    pwm_count = Cy_TCPWM_Counter_GetCounter(base, cntNum);

    #if ERROR_IN_PWM_GATEKILL
    pwm_count += 10;
    #endif
    if (pwm_count == ref_pwm_count)
    {
        return OK_STATUS;
    }
    else
    {
        return ERROR_STATUS;
    }
}


#endif /* (defined(CY_IP_M0S8TCPWM) || defined(CY_IP_MXTCPWM)) */

#if defined(CY_IP_MXTCPWM) && (CY_IP_MXTCPWM_VERSION >= 2U)

#define SELFTEST_GATEKILL_SAMPLE_INTERVAL_US ((uint16_t)1U)
#define SELFTEST_GATEKILL_STOP_WAIT_INTERVALS (100UL)
#define SELFTEST_GATEKILL_SETTLE_INTERVALS   (10UL)
#define SELFTEST_GATEKILL_VERIFY_SAMPLES     (21UL)

static uint32_t SelfTest_PWM_GateKill_ReadLevels(TCPWM_Type const* base, uint32_t cntNum)
{
    uint32_t levels = Cy_TCPWM_PWM_LineOutStatus(base, cntNum, CY_TCPWM_PWM_LINE_PWM);
    levels |= Cy_TCPWM_PWM_LineOutStatus(base, cntNum, CY_TCPWM_PWM_LINE_PWM_INV) << 1UL;
    return levels;
}


static uint8_t SelfTest_PWM_GateKill_CheckOutputs(TCPWM_Type* base, uint32_t cntNum,
                                                  uint32_t expectedLevels,
                                                  const stl_pwm_gatekill_pins_t* pins)
{
    uint32_t status = Cy_TCPWM_PWM_GetStatus(base, cntNum);
    for (uint32_t interval = 0UL; interval < SELFTEST_GATEKILL_STOP_WAIT_INTERVALS; interval++)
    {
        if ((status & CY_TCPWM_PWM_STATUS_COUNTER_RUNNING) == 0UL)
        {
            break;
        }
        Cy_SysLib_DelayUs(SELFTEST_GATEKILL_SAMPLE_INTERVAL_US);
        status = Cy_TCPWM_PWM_GetStatus(base, cntNum);
    }
    if ((status & CY_TCPWM_PWM_STATUS_COUNTER_RUNNING) != 0UL)
    {
        return MTB_STL_ERROR_TIMEOUT;
    }
    #if (CY_IP_MXTCPWM_VERSION >= 3U)
    if ((status & CY_TCPWM_PWM_STATUS_KILL) == 0UL)
    {
        return ERROR_STATUS;
    }
    #endif

    uint32_t referenceCounter = Cy_TCPWM_PWM_GetCounter(base, cntNum);
    for (uint32_t interval = 0UL; interval < SELFTEST_GATEKILL_SETTLE_INTERVALS; interval++)
    {
        Cy_SysLib_DelayUs(SELFTEST_GATEKILL_SAMPLE_INTERVAL_US);
        status = Cy_TCPWM_PWM_GetStatus(base, cntNum);
        #if (CY_IP_MXTCPWM_VERSION >= 3U)
        if ((status & CY_TCPWM_PWM_STATUS_KILL) == 0UL)
        {
            return ERROR_STATUS;
        }
        #endif
        if (((status & CY_TCPWM_PWM_STATUS_COUNTER_RUNNING) != 0UL) ||
            (Cy_TCPWM_PWM_GetCounter(base, cntNum) != referenceCounter))
        {
            return ERROR_STATUS;
        }
    }
    for (uint32_t sample = 0UL; sample < SELFTEST_GATEKILL_VERIFY_SAMPLES; sample++)
    {
        status = Cy_TCPWM_PWM_GetStatus(base, cntNum);
        #if (CY_IP_MXTCPWM_VERSION >= 3U)
        if ((status & CY_TCPWM_PWM_STATUS_KILL) == 0UL)
        {
            return ERROR_STATUS;
        }
        #endif
        uint32_t levels = SelfTest_PWM_GateKill_ReadLevels(base, cntNum);
        #if ERROR_IN_PWM_GATEKILL
        levels ^= 1UL;
        #endif
        if (((status & CY_TCPWM_PWM_STATUS_COUNTER_RUNNING) != 0UL) ||
            (Cy_TCPWM_PWM_GetCounter(base, cntNum) != referenceCounter) ||
            (levels != expectedLevels))
        {
            return ERROR_STATUS;
        }
        uint32_t padLevels = 0UL;
        uint32_t padMask = 0UL;
        if ((pins != NULL) && (pins->linePort != NULL))
        {
            padLevels = Cy_GPIO_Read(pins->linePort, pins->linePin);
            padMask = MTB_STL_PWM_LINE_OUT_HIGH;
        }
        if ((pins != NULL) && (pins->complPort != NULL))
        {
            padLevels |= Cy_GPIO_Read(pins->complPort, pins->complPin) << 1UL;
            padMask |= MTB_STL_PWM_LINE_COMPL_OUT_HIGH;
        }
        if (padLevels != (expectedLevels & padMask))
        {
            return ERROR_STATUS;
        }
        if ((sample + 1UL) < SELFTEST_GATEKILL_VERIFY_SAMPLES)
        {
            Cy_SysLib_DelayUs(SELFTEST_GATEKILL_SAMPLE_INTERVAL_US);
        }
    }
    return OK_STATUS;
}


uint8_t SelfTest_PWM_GateKill_Outputs(TCPWM_Type* base, uint32_t cntNum,
                                      uint32_t expectedLevels, const stl_pwm_gatekill_pins_t* pins)
{
    uint8_t result;
    if ((base == NULL) ||
        ((pins != NULL) && (pins->linePort != NULL) && (!CY_GPIO_IS_PIN_VALID(pins->linePin))) ||
        ((pins != NULL) && (pins->complPort != NULL) && (!CY_GPIO_IS_PIN_VALID(pins->complPin))) ||
        (expectedLevels > (MTB_STL_PWM_LINE_OUT_HIGH | MTB_STL_PWM_LINE_COMPL_OUT_HIGH)))
    {
        result = ERROR_BAD_PARAM;
    }
    else
    {
        bool hasPads = (pins != NULL) && ((pins->linePort != NULL) || (pins->complPort != NULL));
        uint32_t lineMode = 0UL;
        uint32_t complMode = 0UL;
        if (hasPads)
        {
            uint32_t interruptState = Cy_SysLib_EnterCriticalSection();
            if (pins->linePort != NULL)
            {
                lineMode = Cy_GPIO_GetDrivemode(pins->linePort, pins->linePin);
            }
            if (pins->complPort != NULL)
            {
                complMode = Cy_GPIO_GetDrivemode(pins->complPort, pins->complPin);
            }
            if (pins->linePort != NULL)
            {
                Cy_GPIO_SetDrivemode(pins->linePort, pins->linePin,
                                     lineMode | (1UL << CY_GPIO_INBUF_OFFSET));
            }
            if (pins->complPort != NULL)
            {
                Cy_GPIO_SetDrivemode(pins->complPort, pins->complPin,
                                     complMode | (1UL << CY_GPIO_INBUF_OFFSET));
            }
            Cy_SysLib_ExitCriticalSection(interruptState);
        }

        result = SelfTest_PWM_GateKill_CheckOutputs(base, cntNum, expectedLevels, pins);

        if (hasPads)
        {
            uint32_t interruptState = Cy_SysLib_EnterCriticalSection();
            if (pins->linePort != NULL)
            {
                Cy_GPIO_SetDrivemode(pins->linePort, pins->linePin, lineMode);
            }
            if (pins->complPort != NULL)
            {
                Cy_GPIO_SetDrivemode(pins->complPort, pins->complPin, complMode);
            }
            Cy_SysLib_ExitCriticalSection(interruptState);
        }
    }
    return result;
}


#endif /* defined(CY_IP_MXTCPWM) && (CY_IP_MXTCPWM_VERSION >= 2U) */

/* [] END OF FILE */
