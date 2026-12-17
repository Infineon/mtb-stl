/*******************************************************************************
* File Name: SelfTest_Analog.c
*
* Description:
*  This file provides source code for the APIs to perform analog component
*  self tests according to the Class B library.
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
#include "SelfTest_Analog.h"
#include "SelfTest_ErrorInjection.h"
#include "SelfTest_Analog_Adc_Cfg.h"
#include "SelfTest_Analog_Dac_Cfg.h"
#include "SelfTest_Analog_Opamp_Cfg.h"
#include "SelfTest_Analog_PtComp_Cfg.h"

#if defined(CLASSB_SELF_TEST_OPAMP) && defined(CY_IP_MXS22LPPASS)
#define SELFTEST_AUTANALOG_OPAMP_PGA_PERCENT_SCALE   (100U)
#endif

#if (ANALOG_TEST_VREF == ANALOG_TEST_VREF_DUAL_MSC)
static void SelfTest_Clear_MSCv3_Regs(MSC_Type* base);

/*****************************************************************************
* Function Name: SelfTest_Clear_MSCv3_Regs
******************************************************************************
*
* Summary:
*  Clears all the registers of the MSCv3 block.
*
* Parameters:
*  MSC_Type* base - The pointer to a MSC HW block base address.
*
* return:
*  void
*
* Note:
*
*****************************************************************************/
static void SelfTest_Clear_MSCv3_Regs(MSC_Type* base)
{
    uint16_t reg_size =  (uint16_t)sizeof(uint32_t);
    /* Clear general MSCv3 registers */
    for (uint16_t offset = 0; offset <= 0x220u; offset += reg_size)
    {
        Cy_MSC_ClrBits(base, offset, 0xFFFFFFFFuL);
    }

    /* Clear SW_SEL_CSW array */
    for (uint16_t offset = 0x300; offset <= 0x37Cu; offset += reg_size)
    {
        Cy_MSC_ClrBits(base, offset, 0xFFFFFFFFuL);
    }

    /* Clear SW_SEL_CSW_FUNC array */
    for (uint16_t offset = 0x400; offset <= 0x41Cu; offset += reg_size)
    {
        Cy_MSC_ClrBits(base, offset, 0xFFFFFFFFuL);
    }

    /* Clear MODE Structures */
    for (uint16_t offset = 0x500; offset <= 0x550u; offset += reg_size)
    {
        Cy_MSC_ClrBits(base, offset, 0xFFFFFFFFuL);
    }
}


/*****************************************************************************
* Function Name: SelfTest_Init_MSCv3_Vref_Amux_A
******************************************************************************
*
* Summary:
*  Attempts to acquire and configure the MSC block in order to output the internal
*  bandgap voltage reference to AMUXBUS A
*
* Parameters:
*  MSC_Type* base - The pointer to a MSC HW block base address.
*
* return:
*  void
*
* Note:
*
*****************************************************************************/
void SelfTest_Init_MSCv3_Vref_Amux_A(MSC_Type* base)
{
    SelfTest_Clear_MSCv3_Regs(base);
    base->MODE[0].SW_SEL_SH = (uint32_t)(MSC_SW_SEL_SH_VOLTAGE_OUT_SW_CONFIG);
    base->MODE[0].SW_SEL_TOP =
        (MSC_SW_SEL_TOP_CSDBUS_TO_AMUXBUS_A|  MSC_SW_SEL_TOP_BANDGAP_VREF_OUT|
         MSC_SW_SEL_TOP_VOLTAGE_OUT_SW_CONFIG);
    base->CTL =
        (1UL << MSC_CTL_BUF_MODE_Pos) | (1UL << MSC_CTL_ENABLED_Pos)| (1UL << MSC_CTL_SENSE_EN_Pos);
}


/*****************************************************************************
* Function Name: SelfTest_Init_MSCv3_Vdda_Div2_Amux_B
******************************************************************************
*
* Summary:
*  Attempts to acquire and configure the MSC block in order to output the internal
*  vdda/2 reference to AMUXBUS B
*
* Parameters:
*  MSC_Type* base - The pointer to a MSC HW block base address.
*
* return:
*  void
*
* Note:
*
*****************************************************************************/
void SelfTest_Init_MSCv3_Vdda_Div2_Amux_B(MSC_Type* base)
{
    SelfTest_Clear_MSCv3_Regs(base);
    base->MODE[0].SW_SEL_SH =
        (uint32_t)(MSC_SW_SEL_SH_SO_TO_AMUXBUS_B| MSC_SW_SEL_SH_VOLTAGE_OUT_SW_CONFIG);
    base->MODE[0].SW_SEL_TOP =
        (MSC_SW_SEL_TOP_CSDBUS_TO_AMUXBUS_B | MSC_SW_SEL_TOP_VDDA_DIV2_OUT |
         MSC_SW_SEL_TOP_VOLTAGE_OUT_SW_CONFIG);
    base->CTL =
        (1UL <<
         MSC_CTL_BUF_MODE_Pos) | (1UL << MSC_CTL_ENABLED_Pos) | (1UL << MSC_CTL_SENSE_EN_Pos);
}


#endif /* (ANALOG_TEST_VREF == ANALOG_TEST_VREF_DUAL_MSC) */

#if (ANALOG_TEST_VREF == ANALOG_TEST_VREF_CSD_IDAC)
static int16_t stlAnalog_dacOffset = 0;
static void SelfTest_Clear_CSDv2_Regs(CSD_Type* base);
static uint8_t SelfTests_Set_IDAC_Offset(SAR_Type* sar_base, uint32_t channel);
/*****************************************************************************
* Function Name: SelfTest_Clear_CSDv2_Regs
******************************************************************************
*
* Summary:
*  Clears all the registers of the CSDv2 block.
*
* Parameters:
*  CSD_Type* base - The pointer to a CSD HW block base address.
*
* return:
*  void
*
* Note:
*
*****************************************************************************/
static void SelfTest_Clear_CSDv2_Regs(CSD_Type* base)
{
    uint16_t reg_size =  (uint16_t)sizeof(uint32_t);

    for (uint16_t offset = 0; offset <= 0x4u; offset += reg_size)
    {
        Cy_CSD_ClrBits(base, offset, 0xFFFFFFFFuL);
    }

    for (uint16_t offset = 0x80; offset <= 0x8Cu; offset += reg_size)
    {
        Cy_CSD_ClrBits(base, offset, 0xFFFFFFFFuL);
    }

    for (uint16_t offset = 0xD0; offset <= 0xFCu; offset += reg_size)
    {
        Cy_CSD_ClrBits(base, offset, 0xFFFFFFFFuL);
    }

    for (uint16_t offset = 0x180; offset <= 0x18Cu; offset += reg_size)
    {
        Cy_CSD_ClrBits(base, offset, 0xFFFFFFFFuL);
    }

    for (uint16_t offset = 0x180; offset <= 0x18Cu; offset += reg_size)
    {
        Cy_CSD_ClrBits(base, offset, 0xFFFFFFFFuL);
    }

    for (uint16_t offset = 0x1C0; offset <= 0x1C4u; offset += reg_size)
    {
        Cy_CSD_ClrBits(base, offset, 0xFFFFFFFFuL);
    }

    for (uint16_t offset = 0x1F0; offset <= 0x204u; offset += reg_size)
    {
        Cy_CSD_ClrBits(base, offset, 0xFFFFFFFFuL);
    }

    for (uint16_t offset = 0x280; offset <= 0x2C0u; offset += reg_size)
    {
        Cy_CSD_ClrBits(base, offset, 0xFFFFFFFFuL);
    }

    for (uint16_t offset = 0x300; offset <= 0x340u; offset += reg_size)
    {
        Cy_CSD_ClrBits(base, offset, 0xFFFFFFFFuL);
    }
}


/*****************************************************************************
* Function Name: SelfTest_Init_CSDv2_IDACA_Amux_A
******************************************************************************
*
* Summary:
*  Configures the CSDv2 block to output IDAC A to AMUX A
*
* Parameters:
*  CSD_Type* base - The pointer to a CSD HW block base address.
*
* return:
*  void
*
* Note:
*
*****************************************************************************/
void SelfTest_Init_CSDv2_IDACA_Amux_A(CSD_Type* base)
{
    SelfTest_Clear_CSDv2_Regs(base);
    base->IDACA = CSDV2_IDACA_CONFIG;
    base->SW_BYP_SEL = CSDV2_SW_BYP_SEL_IDACA_TO_AMUXA;
    base->CONFIG = CSD_CONFIG_ENABLE_Msk | CSD_CONFIG_SENSE_EN_Msk;
    SelfTest_IDACA_SetValue(base, ANALOG_CSD_IDAC_VALUE1);
}


/*****************************************************************************
* Function Name: SelfTest_Init_CSDv2_IDACB_Amux_B
******************************************************************************
*
* Summary:
*  Configures the CSDv2 block to output IDAC B to AMUX B
*
* Parameters:
*  CSD_Type* base - The pointer to a CSD HW block base address.
*
* return:
*  void
*
* Note:
*
*****************************************************************************/
void SelfTest_Init_CSDv2_IDACB_Amux_B(CSD_Type* base)
{
    SelfTest_Clear_CSDv2_Regs(base);
    base->IDACB = CSDV2_IDACB_CONFIG;
    base->SW_REFGEN_SEL = CSDV2_REF_GEN_SEL_IDACB_TO_AMUXB;
    base->SW_BYP_SEL = CSDV2_SW_BYP_SEL_IDACB_TO_AMUXB;
    base->CONFIG = CSD_CONFIG_ENABLE_Msk | CSD_CONFIG_SENSE_EN_Msk;
    SelfTest_IDACB_SetValue(base, ANALOG_CSD_IDAC_VALUE2);
}


/*****************************************************************************
* Function Name: SelfTest_Init_CSDv2_Dual_IDAC_Out
******************************************************************************
*
* Summary:
*  Configures the CSDv2 block to output IDAC A to Amux A and IDAC B to Amux B
*
* Parameters:
*  CSD_Type* base - The pointer to a CSD HW block base address.
*
* return:
*  void
*
* Note:
*
*****************************************************************************/
void SelfTest_Init_CSDv2_Dual_IDAC_Out(CSD_Type* base)
{
    SelfTest_Clear_CSDv2_Regs(base);
    base->IDACB |= CSDV2_IDACB_CONFIG;
    base->SW_REFGEN_SEL |= CSDV2_REF_GEN_SEL_IDACB_TO_AMUXB;

    base->SW_BYP_SEL |= CSDV2_SW_BYP_SEL_IDACB_TO_AMUXB;
    base->IDACA |= CSDV2_IDACA_CONFIG;
    base->SW_BYP_SEL |= CSDV2_SW_BYP_SEL_IDACA_TO_AMUXA;
    SelfTest_IDACA_SetValue(base, ANALOG_CSD_IDAC_VALUE1);
    SelfTest_IDACB_SetValue(base, ANALOG_CSD_IDAC_VALUE2);
    base->CONFIG |= CSD_CONFIG_ENABLE_Msk | CSD_CONFIG_SENSE_EN_Msk;
}


/*****************************************************************************
* Function Name: SelfTest_IDACA_SetValue
******************************************************************************
*
* Summary:
*  Sets the IDACB register value to configure the current.
*
* Parameters:
*  CSD_Type* base - The pointer to a CSD HW block base address.
*  uint8_t value - The value to be placed in the IDACA register field.
*
* Return:
*   NONE
*
* Note:
*
*****************************************************************************/
void SelfTest_IDACA_SetValue(CSD_Type* base, uint8_t value)
{
    base->IDACA &=  ~(uint32_t)CSD_IDACA_VAL_Msk;
    base->IDACA |= ((((uint32_t)value) << CSD_IDACA_VAL_Pos) & CSD_IDACA_VAL_Msk);
}


/*****************************************************************************
* Function Name: SelfTest_IDACB_SetValue
******************************************************************************
*
* Summary:
*  Sets the IDACA register value to configure the current.
*
* Parameters:
*  CSD_Type* base - The pointer to a CSD HW block base address.
*  uint8_t value - The value to be placed in the IDACB register field.
*
* Return:
*   NONE
*
* Note:
*
*****************************************************************************/
void SelfTest_IDACB_SetValue(CSD_Type* base, uint8_t value)
{
    base->IDACB &=  ~(uint32_t)CSD_IDACB_VAL_Msk;
    base->IDACB |= ((((uint32_t)value) << CSD_IDACB_VAL_Pos) & CSD_IDACB_VAL_Msk);
}


/*****************************************************************************
* Function Name: SelfTests_IDACA_Analog_Calibration
******************************************************************************
* Summary:
*  Determines the IDACA measurement system-offset to use it in ADC and
*  Opamp self tests.
*
* Parameters:
*  CSD_Type* csd_base - The pointer to a CSD HW block base address.
*  SAR_Type* sar_base - The pointer to a SAR ADC HW block base address.
*
* Return:
*  0 - calibration pass
*  1 - calibration failed
*
* Theory:
*  This function stores the offset measured by the ADC and stores the IDAC offset
*  for future calculations.
*
* Note:
*   This function assumes that the ADC and CSD blocks are already configured such
*   that the CSD block is configured as an IDAC attached to an external pull
*   down resistor, and the SAR ADC is reading the voltage generated by the IDAC.
*
*   This function is only needed for the Opamp and ADC Self-Test for
*   ANALOG_TEST_VREF_CSD_IDAC mode.
*
*   This function and Self-Test_IDACB_Analog_Calibration write to the same global
*   offset variable since only one IDAC is needed for ADC and Opamp Self-Test.
*
*****************************************************************************/
uint8_t SelfTests_IDACA_Analog_Calibration(CSD_Type* csd_base, SAR_Type* sar_base)
{
    uint8_t ret = ERROR_STATUS;

    /* Set the test value for IDACA */
    SelfTest_IDACA_SetValue(csd_base, 0x00);

    /* Delay to stabilize IDAC output */
    Cy_SysLib_DelayUs(IDAC_SETTLE_TIME);

    ret = SelfTests_Set_IDAC_Offset(sar_base, ANALOG_ADC_CHNL_IDACA);

    return ret;
}


/*****************************************************************************
* Function Name: SelfTests_IDACB_Analog_Calibration
******************************************************************************
* Summary:
*  Determines IDACB measurement system offset to be later used in ADC and
*  Opamp self tests.
*
* Parameters:
*  CSD_Type* csd_base - The pointer to a CSD HW block base address.
*  SAR_Type* sar_base - The pointer to a SAR ADC HW block base address.
*
* Return:
*  0 - calibration pass
*  1 - calibration failed
*
* Theory:
*  This function stores the offset measured by the ADC and stores the IDAC offset
*  for future calculations.
*
* Note:
*   This function assumes that the ADC and CSD blocks are already configured such
*   that the CSD block is configured as an IDAC attached to an external pull
*   down resistor, and the SAR ADC is reading the voltage generated by the IDAC.
*
*   This function is only needed for the Opamp and ADC Self-Test for
*   ANALOG_TEST_VREF_CSD_IDAC mode.
*
*   This function and SelfTest_IDACA_Analog_Calibration write to the same global
*   offset variable since only one IDAC is needed for ADC and Opamp Self-Test.
*
*****************************************************************************/
uint8_t SelfTests_IDACB_Analog_Calibration(CSD_Type* csd_base, SAR_Type* sar_base)
{
    uint8_t ret = ERROR_STATUS;

    /* Set the test value for IDACB */
    SelfTest_IDACB_SetValue(csd_base, 0x00);

    /* Delay to stabilize IDAC output */
    Cy_SysLib_DelayUs(IDAC_SETTLE_TIME);

    ret = SelfTests_Set_IDAC_Offset(sar_base, ANALOG_ADC_CHNL_IDACB);

    return ret;
}


/*****************************************************************************
* Function Name: SelfTests_Set_IDAC_Offset
******************************************************************************
* Summary:
*  Determines the DAC measurement system-offset to use it in DAC/ADC self tests.
*
* Parameters:
*  SAR_Type* sar_base - The pointer to a SAR ADC HW block base address.
*  uint32_t channel - The channel the voltage needs to be read from.
*
* Return:
*  0 - calibration pass
*  1 - calibration failed
*
* Theory:
*  This function stores the offset measured by the ADC and stores the IDAC offset
*  for future calculations.
*
* Note:
*   This function assumes that the ADC and CSD blocks are already configured such
*   that the CSD block is configured as an IDAC attached to an external pull
*   down resistor, and the SAR ADC is reading the voltage generated by the IDAC.
*
*   This function is only needed for the Opamp and ADC Self-Test for
*   ANALOG_TEST_VREF_CSD_IDAC mode.
*
*****************************************************************************/
static uint8_t SelfTests_Set_IDAC_Offset(SAR_Type* sar_base, uint32_t channel)
{
    uint16_t guardCnt;
    uint8_t ret = ERROR_STATUS;

    /* Start ADC conversion */
    Cy_SAR_StartConvert(sar_base, CY_SAR_START_CONVERT_SINGLE_SHOT);

    /* Wait for the end of conversion using a guard interval > ADC conversion time */
    guardCnt = 0u;
    do
    {
        guardCnt++;
        Cy_SysLib_DelayUs(1u);
    } while((Cy_SAR_IsEndConversion(sar_base,
                                    CY_SAR_RETURN_STATUS) != CY_SAR_SUCCESS) &&
            (guardCnt < ADC_TEST_CON_TIME_uS));

    /* Check if timeout */
    if (guardCnt < ADC_TEST_CON_TIME_uS)
    {
        stlAnalog_dacOffset = Cy_SAR_GetResult16(sar_base, channel);
        stlAnalog_dacOffset = Cy_SAR_CountsTo_mVolts(sar_base, channel, stlAnalog_dacOffset);
        ret = OK_STATUS;
    }
    return ret;
}


#endif /* ANALOG_TEST_VREF == ANALOG_TEST_VREF_CSD_IDAC */


/*****************************************************************************
* Function Name: SelfTests_ADC
******************************************************************************
*
* Summary:
*  Test ADC using internal or external voltage references.
*
* Parameters:
*  SAR_Type* base - The pointer to a structure that describes SAR instance registers.
*  uint32_t channel - The number of the channel to read the voltage.
*  int16_t expected_res - The expected result in mV
*  int16_t accuracy - The threshold above and below the expected acceptable value.
*
* return:
*  0 - test pass
*  1 - test failed
*
* Theory:
*  This function uses the SAR ADC and reads "known" voltage references
*  to test the ADC functionality. The user must configure the ADC and
*  the input voltage before the self test.
*
*****************************************************************************/
#if defined(CY_IP_M0S8PASS4A_SAR) || defined(CY_IP_MXS40PASS_SAR)
uint8_t SelfTests_ADC(SAR_Type* base, uint32_t channel, int16_t expected_res, int16_t accuracy,
                      uint32_t vbg_channel, bool count_to_mV)
{
    (void)vbg_channel;
    int16_t adc_res = 0;

    uint16_t guardCnt;
    uint8_t ret = ERROR_STATUS;
    /* Start ADC conversion */
    Cy_SAR_StartConvert(base, CY_SAR_START_CONVERT_SINGLE_SHOT);

    /* Wait for the end of conversion using a guard interval > ADC conversion time */
    guardCnt = 0u;
    do
    {
        guardCnt++;
        Cy_SysLib_DelayUs(1u);
    } while((Cy_SAR_IsEndConversion(base,
                                    CY_SAR_RETURN_STATUS) != CY_SAR_SUCCESS) &&
            (guardCnt < ADC_TEST_CON_TIME_uS));

    /* Check if timeout */
    if (guardCnt < ADC_TEST_CON_TIME_uS)
    {
        /* Read the value from ADC */
        adc_res = Cy_SAR_GetResult16(base, channel);
        if (count_to_mV)
        {
            adc_res = Cy_SAR_CountsTo_mVolts(base, channel, adc_res);
        }

        #if (ANALOG_TEST_VREF == ANALOG_TEST_VREF_CSD_IDAC)
        if (adc_res > stlAnalog_dacOffset)
        {
            adc_res = adc_res - stlAnalog_dacOffset;
        }
        #endif /* ANALOG_TEST_VREF == ANALOG_TEST_VREF_CSD_IDAC */

        #if ERROR_IN_ADC
        adc_res += 2*ANALOG_ADC_ACCURACY;
        #endif
        ret = OK_STATUS;
    }


    /* Check that the measured results are in the range */
    if (ret == OK_STATUS)
    {
        if ((adc_res < (expected_res - accuracy)) || (adc_res > (expected_res + accuracy)))
        {
            ret = ERROR_STATUS;
        }
    }

    return ret;
}


#elif defined (CY_IP_MXS40EPASS_ESAR)
uint8_t SelfTests_ADC(PASS_SAR_Type* base, uint32_t channel, int16_t expected_res, int16_t accuracy,
                      uint32_t vbg_channel, bool count_to_mV)
{
    float adc_res = 0.0f;

    uint16_t guardCnt;
    uint8_t ret = ERROR_STATUS;

    /* Obtaining conversion results in counts */
    uint16_t resultVBG;
    uint16_t resultAN0;

    /* Trigger a software start */
    Cy_SAR2_Channel_SoftwareTrigger(base, channel);

    /* Wait for the end of conversion using a guard interval > ADC conversion time */
    guardCnt = 0u;
    do
    {
        guardCnt++;
        Cy_SysLib_DelayUs(1u);
    } while((CY_SAR2_INT_GRP_DONE != Cy_SAR2_Channel_GetInterruptStatus(base, vbg_channel)) &&
            (guardCnt < ADC_TEST_CON_TIME_uS));

    /* Check if timeout */
    if (guardCnt < ADC_TEST_CON_TIME_uS)
    {
        /* Read the value from ADC */
        if (count_to_mV)
        {
            resultVBG = Cy_SAR2_Channel_GetResult(base, vbg_channel, NULL);
        }
        resultAN0 = Cy_SAR2_Channel_GetResult(base, channel, NULL);
        /* Clear the interrupt source */
        Cy_SAR2_Channel_ClearInterrupt(base, channel, CY_SAR2_INT_GRP_DONE);

        if (count_to_mV)
        {
            /* Calculate the conversion results in volts */
            adc_res = ((float)resultAN0 * 900.0f) / (float)resultVBG;
        }
        else
        {
            adc_res = (float)resultAN0;
        }

        #if ERROR_IN_ADC
        adc_res += 2*ANALOG_ADC_ACCURACY;
        #endif
        ret = OK_STATUS;
    }

    /* Check that the measured results are in the range */
    if (ret == OK_STATUS)
    {
        float exp_min_acc = (float)expected_res - (float)accuracy;
        float exp_pl_acc = (float)expected_res + (float)accuracy;
        if ((adc_res < exp_min_acc) || (adc_res > exp_pl_acc))
        {
            ret = ERROR_STATUS;
        }
    }

    return ret;
}


#elif defined(CY_IP_MXS40MCPASS)
uint8_t SelfTests_ADC(uint32_t group, uint32_t channel, int16_t expected_res, int16_t accuracy,
                      uint32_t vbg_channel, bool count_to_mV)
{
    (void)vbg_channel;
    (void)count_to_mV;
    (void)group;
    int16_t adc_res = 0;
    uint32_t result_status = 0;

    uint16_t guardCnt;
    uint8_t ret = ERROR_STATUS;

    /* Start the HPPASS autonomous controller (AC) from state 0, do not wait for HPPASS block to be ready */
    if (CY_HPPASS_SUCCESS != Cy_HPPASS_AC_Start(0U, 0U))
    {
        CY_ASSERT(0);
    }

    /* Check SAR ADC busy status */
    while (Cy_HPPASS_SAR_IsBusy())
    {
    }
    Cy_SysLib_Delay(100u);
    /* Start ADC conversion */
    /* Trigger SAR ADC */
    if (CY_HPPASS_SUCCESS != Cy_HPPASS_SetFwTrigger((uint8_t)channel))
    {
        CY_ASSERT(0);
    }

    /* Wait for the end of conversion using a guard interval > ADC conversion time */
    guardCnt = 0u;

    do
    {
        guardCnt++;
        result_status = Cy_HPPASS_SAR_Result_GetStatus();
    } while(((result_status & (1UL << channel)) == 0U) && (guardCnt < ADC_TEST_CON_TIME_uS));

    /* Check if timeout */
    if (guardCnt < ADC_TEST_CON_TIME_uS)
    {
        /* Get the channel data */
        adc_res = (int16_t)Cy_HPPASS_SAR_Result_ChannelRead((uint8_t)channel);

        #if ERROR_IN_ADC
        adc_res += 2*ANALOG_ADC_ACCURACY;
        #endif
        ret = OK_STATUS;
    }

    /* Clear the result status */
    Cy_HPPASS_SAR_Result_ClearStatus(1UL << channel);

    /* Check that the measured results are in the range */
    if (ret == OK_STATUS)
    {
        if ((adc_res < (expected_res - accuracy)) || (adc_res > (expected_res + accuracy)))
        {
            ret = ERROR_STATUS;
        }
    }

    return ret;
}


uint8_t SelfTests_ADC_TrigIn(uint32_t group, uint32_t channel, int32_t expected_res, int32_t accuracy, uint32_t trig_in)
{
    (void)group;
    int32_t adc_res = 0;
    uint32_t result_status = 0;

    uint16_t guardCnt;
    uint8_t ret = ERROR_STATUS;

    /* Start the HPPASS autonomous controller (AC) from state 0, do not wait for HPPASS block to be ready */
    if (CY_HPPASS_SUCCESS == Cy_HPPASS_AC_Start(0U, 0U))
    {
        /* Time for system readiness */
        Cy_SysLib_Delay(40u);

        /* Check SAR ADC busy status */
        guardCnt = 0u;
        while (Cy_HPPASS_SAR_IsBusy() && (guardCnt < ADC_TEST_CON_TIME_uS))
        {
            Cy_SysLib_DelayUs(1u);
            guardCnt++;
        }

        if (guardCnt < ADC_TEST_CON_TIME_uS)
        {
            /* Start ADC conversion */
            /* Trigger SAR ADC */
            if (CY_HPPASS_SUCCESS == Cy_HPPASS_SetFwTrigger((uint8_t)trig_in))
            {
                /* Wait for the end of conversion using a guard interval > ADC conversion time */
                guardCnt = 0u;
                do
                {
                    Cy_SysLib_DelayUs(1u);
                    result_status = Cy_HPPASS_SAR_Result_GetStatus();
                    guardCnt++;
                } while(((result_status & (1UL << channel)) == 0U) && (guardCnt < ADC_TEST_CON_TIME_uS));

                if (guardCnt < ADC_TEST_CON_TIME_uS)
                {
                    /* Get the channel data */
                    adc_res = Cy_HPPASS_SAR_Result_ChannelRead((uint8_t)channel);

                    #if ERROR_IN_ADC
                    adc_res += 2*ANALOG_ADC_ACCURACY;
                    #endif
                    ret = OK_STATUS;
                }

                /* Clear the result status */
                Cy_HPPASS_SAR_Result_ClearStatus(1UL << channel);
            }
        }
    }

    /* Check that the measured results are in the range */
    if (ret == OK_STATUS)
    {
        if ((adc_res < (expected_res - accuracy)) || (adc_res > (expected_res + accuracy)))
        {
            ret = ERROR_STATUS;
        }
    }

    return ret;
}


#if defined(CY_IP_MXS40MCPASS) && (CY_IP_MXS40MCPASS_VERSION >= 3u)
/*******************************************************************************
* Static HPPASS Configuration for DAC R2R Self-Test
*
* These structures replace the configuration generated from design.modus so
* that SelfTests_DAC_TrigIn() is independent of cycfg_peripherals.c.
*
* Hardware topology:
*   DAC 0 output → AN_A5 pin → HPPASS AROUTE → SAR direct sampler 5 → SAR channel 5
*                             SAR group 0, firmware trigger 0 (CY_HPPASS_TRIG_0_MSK)
*   DAC 1 output → AN_B5 pin → HPPASS AROUTE → SAR muxed sampler 13 (AIO_B_5, MUX1_SEL=0) → SAR channel 18
*                             SAR group 1, firmware trigger 1 (CY_HPPASS_TRIG_1_MSK)
*******************************************************************************/
/** HPPASS startup clock divider for CLK_HF = 180 MHz (CLK_INFRA = 90 MHz).
 *  Chosen so that each startup count tick is ~200 ns: 18 * (1/90 MHz) = 200 ns. */
#define STL_HPPASS_CLK_HF_DIV           (18U)
/** CLK_INFRA = CLK_HF / 2 in MHz. Used to derive the startup tick period. */
#define STL_HPPASS_CLK_INFRA_MHZ        (90U)
/** Startup clock tick period in nanoseconds (= STL_HPPASS_CLK_HF_DIV / CLK_INFRA). */
#define STL_HPPASS_STARTUP_TICK_NS      ((STL_HPPASS_CLK_HF_DIV * 1000U) / STL_HPPASS_CLK_INFRA_MHZ)
/** Desired SAR power-up delay in microseconds. */
#define STL_HPPASS_SAR_STARTUP_US       (40U)
/** startup[].count value: hardware adds 1, so actual delay =
 *  (STL_HPPASS_SAR_STARTUP_COUNT + 1) * STL_HPPASS_STARTUP_TICK_NS ≈ STL_HPPASS_SAR_STARTUP_US µs. */
#define STL_HPPASS_SAR_STARTUP_COUNT    ((STL_HPPASS_SAR_STARTUP_US * 1000U) / STL_HPPASS_STARTUP_TICK_NS)
#define STL_DAC0_OUT_SAMP_MSK           ((uint16_t)(1U << SELFTEST_HPPASS_DAC0_R2R_SAR_CHAN_IDX))
/** DAC1: muxed sampler 13 (bit 1 of muxSampEnMsk/muxSampMsk), MUX1_SEL=0 → AIO_B_5 → AN_B5.
 *  DAC buffer 1 output (bufferOutputSelect=0) routes to AIO_B_5 input of sampler 13. */
#define STL_DAC1_OUT_MUX_SAMP_MSK       (0x2U)
/** MUX1_SEL value 0 = AIO_B_5 (AN_B5); result channel for sampler 13 = 18 + 0 = 18. */
#define STL_DAC1_OUT_MUX_CHAN_IDX       (0U)
/** DAC load mode */
#define STL_DAC_BUF_PWR_ULTRA           (3U)
/** DAC settling time */
#define DAC_R2R_SETTLE_TIME_uS          (1000U)

static const cy_stc_hppass_ac_stt_t stlAnalog_dacR2rStt[] =
{
    {
        .condition      = (cy_en_hppass_condition_t)CY_HPPASS_CONDITION_FALSE,
        .action         = CY_HPPASS_ACTION_STOP,
        .branchStateIdx = 0U,
        .interrupt      = false,
        .count          = 1U,
        .gpioOutUnlock  = false,
        .gpioOutMsk     = 0U,
        .csgUnlock      =
        {
            false, false, false,
            false, false, false,
            false, false, false,
        },
        .csgEnable      =
        {
            false, false, false,
            false, false, false,
            false, false, false,
        },
        .csgDacTrig     =
        {
            false, false, false,
            false, false, false,
            false, false, false,
        },
        .sarUnlock      = true,
        .sarEnable      = true,
        .sarGrpMsk      = 0U,
        .sarMux         =
        {
            { false, 0U },
            { false, 0U },
            { false, 0U },
            { false, 0U },
        },
    },
};

/* SAR channel 5: DAC0 output readback (AN_A5, direct sampler 5) */
static const cy_stc_hppass_sar_chan_t stlAnalog_dacR2rSarChan0 =
{
    .diff       = false,
    .sign       = false,
    .rightAlign = true,
    .avg        = CY_HPPASS_SAR_AVG_DISABLED,
    .limit      = CY_HPPASS_SAR_LIMIT_DISABLED,
    .result     = true,
    .fifo       = CY_HPPASS_FIFO_DISABLED,
};

/* SAR group 0: DAC0 — direct sampler 5 (AN_A5), triggered by FW trigger 0 */
static const cy_stc_hppass_sar_grp_t stlAnalog_dacR2rSarGrp0 =
{
    .dirSampMsk = STL_DAC0_OUT_SAMP_MSK,
    .muxSampMsk = 0x0U,
    .muxChanIdx =
    {
        0U,
        0U,
        0U,
        0U,
    },
    .trig       = CY_HPPASS_SAR_TRIG_0,
    .sampTime   = CY_HPPASS_SAR_SAMP_TIME_0,
    .priority   = true,
    .continuous = false,
};

/* SAR channel 18: DAC1 output readback (AN_B5, muxed sampler 13, MUX1_SEL=0 → AIO_B_5) */
static const cy_stc_hppass_sar_chan_t stlAnalog_dacR2rSarChan1 =
{
    .diff       = false,
    .sign       = false,
    .rightAlign = true,
    .avg        = CY_HPPASS_SAR_AVG_DISABLED,
    .limit      = CY_HPPASS_SAR_LIMIT_DISABLED,
    .result     = true,
    .fifo       = CY_HPPASS_FIFO_DISABLED,
};

/* SAR group 1: DAC1 — muxed sampler 13 (AIO_B_5 / AN_B5), triggered by FW trigger 1.
 * MUX1_SEL=0 selects AIO_B_5; muxChanIdx[1]=0; result channel = 18 + 0 = 18. */
static const cy_stc_hppass_sar_grp_t stlAnalog_dacR2rSarGrp1 =
{
    .dirSampMsk = 0x0U,
    .muxSampMsk = STL_DAC1_OUT_MUX_SAMP_MSK,
    .muxChanIdx =
    {
        0U,
        STL_DAC1_OUT_MUX_CHAN_IDX,
        0U,
        0U,
    },
    .trig       = CY_HPPASS_SAR_TRIG_1,
    .sampTime   = CY_HPPASS_SAR_SAMP_TIME_0,
    .priority   = true,
    .continuous = false,
};

static const cy_stc_hppass_sar_t stlAnalog_dacR2rSar =
{
    .vref         = CY_HPPASS_SAR_VREF_VDDA,
    .lowSupply    = false,
    .offsetCal    = false,
    .linearCal    = false,
    .gainCal      = false,
    .chanId       = false,
    .aroute       = true,
    .dirSampEnMsk = STL_DAC0_OUT_SAMP_MSK,
    .muxSampEnMsk = STL_DAC1_OUT_MUX_SAMP_MSK,
    .holdCount    = 0xFFU,
    .dirSampGain  =
    {
        CY_HPPASS_SAR_SAMP_GAIN_1, CY_HPPASS_SAR_SAMP_GAIN_1,
        CY_HPPASS_SAR_SAMP_GAIN_1, CY_HPPASS_SAR_SAMP_GAIN_1,
        CY_HPPASS_SAR_SAMP_GAIN_1, CY_HPPASS_SAR_SAMP_GAIN_1,
        CY_HPPASS_SAR_SAMP_GAIN_1, CY_HPPASS_SAR_SAMP_GAIN_1,
        CY_HPPASS_SAR_SAMP_GAIN_1, CY_HPPASS_SAR_SAMP_GAIN_1,
        CY_HPPASS_SAR_SAMP_GAIN_1, CY_HPPASS_SAR_SAMP_GAIN_1,
    },
    .muxSampGain  =
    {
        CY_HPPASS_SAR_SAMP_GAIN_1, CY_HPPASS_SAR_SAMP_GAIN_1,
        CY_HPPASS_SAR_SAMP_GAIN_1, CY_HPPASS_SAR_SAMP_GAIN_1,
    },
    .sampTime     =
    {
        512U,
        32U,
        32U,
    },
    .chan         =
    {
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        &stlAnalog_dacR2rSarChan0, /* ch  5 = DAC0 (AN_A5, direct sampler 5) */
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        &stlAnalog_dacR2rSarChan1, /* ch 18 = DAC1 (AN_B5, muxed sampler 13, MUX1_SEL=0) */
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
    },
    .grp          =
    {
        &stlAnalog_dacR2rSarGrp0, /* group 0 - DAC0 (AN_A5), trigger 0 */
        &stlAnalog_dacR2rSarGrp1, /* group 1 - DAC1 (AN_B5), trigger 1 */
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
    },
    .limit        =
    {
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
    },
    .muxMode      =
    {
        CY_HPPASS_SAR_MUX_SEQ, CY_HPPASS_SAR_MUX_SEQ,
        CY_HPPASS_SAR_MUX_SEQ, CY_HPPASS_SAR_MUX_SEQ,
    },
    .fir          =
    {
        NULL,
        NULL,
    },
    .fifo         = NULL,
};

static const cy_stc_hppass_cfg_t stlAnalog_dacR2rHppassCfg =
{
    .ac                               =
    {
        .sttEntriesNum                = 1U,
        .stt                          = stlAnalog_dacR2rStt,
        .gpioOutEnMsk                 = 0U,
        .startupClkDiv                = STL_HPPASS_CLK_HF_DIV,
        .startup                      =
        {
            {
                .count                = STL_HPPASS_SAR_STARTUP_COUNT,
                .sar                  = true,
                .csgChan              = false,
                .csgSlice             = false,
                .csgReady             = false,
            },
            {
                .count                = 0U,
                .sar                  = false,
                .csgChan              = false,
                .csgSlice             = false,
                .csgReady             = false,
            },
            {
                .count                = 0U,
                .sar                  = false,
                .csgChan              = false,
                .csgSlice             = false,
                .csgReady             = false,
            },
            {
                .count                = 0U,
                .sar                  = false,
                .csgChan              = false,
                .csgSlice             = false,
                .csgReady             = false,
            },
        },
    },
    .csg                              = NULL,
    .sar                              = &stlAnalog_dacR2rSar,
    .trigIn                           =
    {
        /* [0] DAC0 */
        {
            .type                     = CY_HPPASS_TR_FW_LEVEL,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        /* [1] DAC1 */
        {
            .type                     = CY_HPPASS_TR_FW_LEVEL,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
        {
            .type                     = CY_HPPASS_TR_DISABLED,
            .hwMode                   = CY_HPPASS_PULSE_ON_POS_DOUBLE_SYNC,
        },
    },
    .trigPulse                        =
    {
        CY_HPPASS_DISABLED, CY_HPPASS_DISABLED, CY_HPPASS_DISABLED, CY_HPPASS_DISABLED,
        CY_HPPASS_DISABLED, CY_HPPASS_DISABLED, CY_HPPASS_DISABLED, CY_HPPASS_DISABLED,
        CY_HPPASS_DISABLED, CY_HPPASS_DISABLED, CY_HPPASS_DISABLED, CY_HPPASS_DISABLED,
        CY_HPPASS_DISABLED, CY_HPPASS_DISABLED, CY_HPPASS_DISABLED, CY_HPPASS_DISABLED,
    },
    .trigLevel                        =
    {
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
        {
            .syncBypass               = true,
            .compMsk                  = 0U,
            .limitMsk                 = 0U,
            .compRemapMsk             = 0U,
            .dacFifoBelowThresholdMsk = 0U,
        },
    },
    .vrefSel                          = 1U,
};

static const cy_stc_hppass_dac_buf_config_t stlAnalog_dacR2rBufCfg =
{
    .startTriggerSelect         = CY_HPPASS_DAC_TRIG_DISABLED,
    .updateTriggerSelect        = CY_HPPASS_DAC_TRIG_DISABLED,
    .mode                       = CY_HPPASS_DAC_BUF_MODE_BUFFERED,
    .continuousMode             = false,
    .skipTriggerEnable          = false,
    .paramSyncEnable            = false,
    .stepSize                   = 0U,
    .fifoAccessMode             = 0U,
    .paramSyncReady             = false,
    .valueA                     = 0U,
    .valueB                     = 0U,
    .updatePeriodInteger        = 0U,
    .updatePeriodFractional     = 0U,
    .powerEnable                = true,
    .comparatorEnable           = false,
    .compDirection              = CY_HPPASS_DAC_COMP_DIR_RISING,
    .comparatorHysteresisEnable = false,
    .enableGainBoost            = false,
    .referenceSelect            = 0,
    .bufferOutputSelect         = 0,
    .powerMode                  = STL_DAC_BUF_PWR_ULTRA,
    .chargePumpEnable           = true,
    .adcLoopbackChannel         = 0U,
};

uint8_t SelfTests_DAC_TrigIn(uint8_t dac_idx, uint32_t dac_val,
                             int32_t expected_res, int32_t accuracy)
{
    /* Derive SAR channel and FW trigger mask from the DAC index.
     *   DAC 0 → direct sampler 5 (AN_A5),              SAR ch  5, trigger 0
     *   DAC 1 → muxed sampler 13 MUX1_SEL=0 (AN_B5),  SAR ch 18, trigger 1 */
    uint32_t channel = (dac_idx == 0U) ?
                       SELFTEST_HPPASS_DAC0_R2R_SAR_CHAN_IDX :
                       SELFTEST_HPPASS_DAC1_R2R_SAR_CHAN_IDX;
    uint32_t trig_in = (dac_idx == 0U) ?
                       CY_HPPASS_TRIG_0_MSK :
                       CY_HPPASS_TRIG_1_MSK;

    int32_t adc_res = 0;
    uint32_t result_status = 0;

    uint16_t guardCnt;
    uint8_t ret = ERROR_STATUS;

    /* De-initialize HPPASS first: Cy_HPPASS_Init fails if AC is already running
     * (e.g. started by the application via init_cycfg_all). */
    Cy_HPPASS_DeInit();

    if (CY_RSLT_SUCCESS == Cy_HPPASS_Init(&stlAnalog_dacR2rHppassCfg))
    {
        /* Initialize and enable the requested DAC buffer */
        (void)Cy_HPPASS_DAC_Init(dac_idx, &stlAnalog_dacR2rBufCfg);
        Cy_HPPASS_DAC_Enable(dac_idx);

        /* Start the HPPASS autonomous controller (AC) from state 0 */
        if (CY_HPPASS_SUCCESS == Cy_HPPASS_AC_Start(0U, 0U))
        {
            /* Time for system readiness */
            Cy_SysLib_Delay(40u);

            /* Check DAC busy status. */
            guardCnt = 0u;
            while (!Cy_HPPASS_DAC_Is_Ready(dac_idx) && (guardCnt < DAC_R2R_SETTLE_TIME_uS))
            {
                Cy_SysLib_DelayUs(1u);
                guardCnt++;
            }

            if (guardCnt < DAC_R2R_SETTLE_TIME_uS)
            {
                /* Set DAC mode */
                Cy_HPPASS_DAC_ModeSet(dac_idx, CY_HPPASS_DAC_BUF_MODE_BUFFERED);

                /* Write DAC Buffer data directly. */
                Cy_HPPASS_DAC_WriteValue(dac_idx, dac_val);

                /* Wait for the data to finish loading. */
                guardCnt = 0u;
                while ((Cy_HPPASS_DAC_Buf_IsBusy(dac_idx) == true) && (guardCnt < DAC_R2R_SETTLE_TIME_uS))
                {
                    Cy_SysLib_DelayUs(1u);
                    guardCnt++;
                }

                if (guardCnt < DAC_R2R_SETTLE_TIME_uS)
                {
                    /* Check SAR ADC busy status */
                    guardCnt = 0u;
                    while (Cy_HPPASS_SAR_IsBusy() && (guardCnt < ADC_TEST_CON_TIME_uS))
                    {
                        Cy_SysLib_DelayUs(1u);
                        guardCnt++;
                    }

                    if (guardCnt < ADC_TEST_CON_TIME_uS)
                    {
                        /* Start ADC conversion */
                        /* Trigger SAR ADC */
                        if (CY_HPPASS_SUCCESS == Cy_HPPASS_SetFwTrigger((uint8_t)trig_in))
                        {
                            /* Wait for the end of conversion using a guard interval > ADC conversion time */
                            guardCnt = 0u;
                            do
                            {
                                Cy_SysLib_DelayUs(1u);
                                result_status = Cy_HPPASS_SAR_Result_GetStatus();
                                guardCnt++;
                            } while(((result_status & (1UL << channel)) == 0U) && (guardCnt < ADC_TEST_CON_TIME_uS));

                            if (guardCnt < ADC_TEST_CON_TIME_uS)
                            {
                                /* Get the channel data */
                                adc_res = Cy_HPPASS_SAR_Result_ChannelRead((uint8_t)channel);

                                #if ERROR_IN_DAC
                                adc_res += 2*ANALOG_ADC_ACCURACY;
                                #endif
                                ret = OK_STATUS;
                            }

                            /* Clear the result status */
                            Cy_HPPASS_SAR_Result_ClearStatus(1UL << channel);
                        }
                    }
                }
            }
        }
    }

    /* Check that the measured results are in the range */
    if (ret == OK_STATUS)
    {
        if ((adc_res < (expected_res - accuracy)) || (adc_res > (expected_res + accuracy)))
        {
            ret = ERROR_STATUS;
        }
    }

    return ret;
}


uint8_t SelfTests_AFE_TrigIn(uint32_t group, uint32_t channel, int32_t expected_res, int32_t accuracy, uint32_t trig_in)
{
    (void)group;
    int32_t adc_res = 0;
    uint32_t result_status = 0;

    uint16_t guardCnt;
    uint8_t ret = ERROR_STATUS;

    /* Start the HPPASS autonomous controller (AC) from state 0, do not wait for HPPASS block to be ready */
    if (CY_HPPASS_SUCCESS == Cy_HPPASS_AC_Start(0U, 0U))
    {
        /* Time for system readiness */
        Cy_SysLib_Delay(40u);

        /* Check SAR ADC busy status */
        guardCnt = 0u;
        while (Cy_HPPASS_SAR_IsBusy() && (guardCnt < ADC_TEST_CON_TIME_uS))
        {
            Cy_SysLib_DelayUs(1u);
            guardCnt++;
        }

        if (guardCnt < ADC_TEST_CON_TIME_uS)
        {
            /* Start ADC conversion */
            /* Trigger SAR ADC */
            if (CY_HPPASS_SUCCESS == Cy_HPPASS_SetFwTrigger((uint8_t)trig_in))
            {
                /* Wait for the end of conversion using a guard interval > ADC conversion time */
                guardCnt = 0u;
                do
                {
                    Cy_SysLib_DelayUs(1u);
                    result_status = Cy_HPPASS_SAR_Result_GetStatus();
                    guardCnt++;
                } while(((result_status & (1UL << channel)) == 0U) && (guardCnt < ADC_TEST_CON_TIME_uS));

                if (guardCnt < ADC_TEST_CON_TIME_uS)
                {
                    /* Get the channel data */
                    adc_res = Cy_HPPASS_SAR_Result_ChannelRead((uint8_t)channel);

                    #if ERROR_IN_ADC
                    adc_res += 2*ANALOG_ADC_ACCURACY;
                    #endif
                    ret = OK_STATUS;
                }

                /* Clear the result status */
                Cy_HPPASS_SAR_Result_ClearStatus(1UL << channel);
            }
        }
    }

    /* Check that the measured results are in the range */
    if (ret == OK_STATUS)
    {
        if ((adc_res < (expected_res - accuracy)) || (adc_res > (expected_res + accuracy)))
        {
            ret = ERROR_STATUS;
        }
    }

    return ret;
}


#endif /* defined(CY_IP_MXS40MCPASS) && (CY_IP_MXS40MCPASS_VERSION >= 3u) */


#endif /* defined(CY_IP_M0S8PASS4A_SAR) || defined(CY_IP_MXS40PASS_SAR) */


#if defined(CLASSB_SELF_TEST_ADC) && defined(CY_IP_MXS22LPPASS)
#define SELFTEST_ADC_ERR_NOT_RUN (-1)
#define SELFTEST_ADC_ERR_PWR_DN (-2)
#define SELFTEST_ADC_ERR_CONFIG (-3)
#define SELFTEST_ADC_ERR_DAC (-4)
#define SELFTEST_ADC_ERR_AC_TIMEOUT (-5)
#define SELFTEST_ADC_ERR_RESULT_TIMEOUT (-6)
#define SELFTEST_ADC_ERR_CFG_RESTORE (-7)

/** Delay around the Autonomous Analog disable, uS */
#define STL_ADC_TEST_OFF_DELAY_US (100U)
/** Guard time for the switched digital supply to report power-down after disable, uS */
#define STL_ADC_TEST_PWR_DN_TIMEOUT_US (1000U)
/** Delay between starting the Autonomous Controller and polling its status, uS */
#define STL_ADC_TEST_AC_START_DELAY_US (50U)
/** Delay for the LPPASS analog blocks to power up after enable, uS */
#define STL_ADC_TEST_POWERUP_US (250U)
/** Guard time for the Autonomous Controller to reach its stop state, uS */
#define STL_ADC_TEST_AC_TIMEOUT_US (5000U)

static bool SelfTest_Adc_Disable(void);

/*****************************************************************************
* Function Name: SelfTest_Adc_Disable
******************************************************************************
*
* Summary:
*  Disables the Autonomous Analog and waits until its switched digital supply
*  is reported off, so that the next enable starts from a cleared block and
*  the new configuration is not wiped by a late power-down.
*
* return:
*  true  - Switched digital supply reported off
*  false - Guard time expired, the block must not be re-enabled
*
*****************************************************************************/
static bool SelfTest_Adc_Disable(void)
{
    uint32_t guardCnt = 0U;

    Cy_AutAnalog_Disable();

    while ((0U != _FLD2VAL(ACTRLR_PWR_STATUS_SW_OK, AUTANALOG_AC_PWR_STATUS(ACTRLR_BASE))) &&
           (guardCnt < STL_ADC_TEST_PWR_DN_TIMEOUT_US))
    {
        Cy_SysLib_DelayUs(1U);
        guardCnt++;
    }

    Cy_SysLib_DelayUs(STL_ADC_TEST_OFF_DELAY_US);

    return (0U == _FLD2VAL(ACTRLR_PWR_STATUS_SW_OK, AUTANALOG_AC_PWR_STATUS(ACTRLR_BASE)));
}


/*****************************************************************************
* Function Name: SelfTests_ADC
******************************************************************************
*
* Summary:
*  Performs the ADC test: saves the application's Autonomous Analog interrupt
*  and FIFO interrupt masks, stops the Autonomous Analog, loads the test
*  configuration, writes expected_res to DAC0, reads the SAR MUX0 result and
*  verifies that it is in the accuracy range. Afterwards the Autonomous
*  Analog is disabled and, if user_setup is provided, re-initialized
*  with it and its block and FIFO interrupt masks are restored to the values
*  they had before the call.
*
* Parameters:
*  int32_t expected_res - Expected DAC code / SAR result in counts.
*  int32_t accuracy - Accuracy in counts.
*  int32_t* measured - Receives the measured counts. Negative if no result
*                      was obtained: -1 not run, -2 the block did not power
*                      down (before loading the test configuration or before
*                      restoring user_setup), -3 configuration load
*                      failed, -4 DAC read-back mismatch, -5 Autonomous
*                      Controller did not stop, -6 no new conversion result
*                      within the timeout, -7 the user configuration could
*                      not be restored. May be NULL.
*  const cy_stc_autanalog_t* user_setup - The application Autonomous
*                      Analog configuration to restore after the test. NULL
*                      leaves the block disabled. When provided, the block
*                      must be enabled at the call so its interrupt masks can
*                      be read.
*
* return:
*  OK_STATUS - Test passed and the user configuration was restored
*  ERROR_STATUS - Test failed, the test could not be run, the block did not
*                 power down (it is then not re-enabled and the user
*                 configuration is not restored), or the user configuration
*                 could not be restored
*
*****************************************************************************/
uint8_t SelfTests_ADC(int32_t expected_res, int32_t accuracy, int32_t* measured,
                      const cy_stc_autanalog_t* user_setup)
{
    const uint16_t chanMask = (uint16_t)(1UL << STL_ADC_TEST_SAR_CH);
    uint32_t guardCnt;
    int32_t dac_code;
    int32_t adc_res = SELFTEST_ADC_ERR_NOT_RUN;
    uint8_t status = OK_STATUS;
    uint32_t savedIntrMask = 0U;
    uint32_t savedFifoIntrMask = 0U;

    if (NULL != user_setup)
    {
        /* Run-time masks are not part of the configuration structure and are cleared by the disable */
        savedIntrMask = Cy_AutAnalog_GetInterruptMask();
        savedFifoIntrMask = Cy_AutAnalog_FIFO_GetInterruptMask(0U);
    }

    /* Disable the Autonomous Analog to start from a cleared block regardless of what the caller left running */
    if (!SelfTest_Adc_Disable())
    {
        adc_res = SELFTEST_ADC_ERR_PWR_DN;
        status = ERROR_STATUS;
    }

    /* Load Autonomous Analog configuration */
    if (OK_STATUS == status)
    {
        Cy_AutAnalog_Enable();
        Cy_SysLib_DelayUs(STL_ADC_TEST_POWERUP_US);

        if ((uint32_t)CY_AUTANALOG_SUCCESS != Cy_AutAnalog_Init(&stl_adc_test_init))
        {
            adc_res = SELFTEST_ADC_ERR_CONFIG;
            status = ERROR_STATUS;
        }
    }

    if (OK_STATUS == status)
    {
        /* Start the Autonomous Controller */
        Cy_AutAnalog_RunControllerState(STL_ADC_TEST_AC_ENTRY_STATE);
        guardCnt = 0U;
        cy_stc_autanalog_state_t ctrlState;
        (void)Cy_AutAnalog_GetControllerState(&ctrlState);
        while ((ctrlState.ac.state != STL_ADC_TEST_AC_DAC_STATE) && (guardCnt < STL_ADC_TEST_AC_TIMEOUT_US))
        {
            (void)Cy_AutAnalog_GetControllerState(&ctrlState);
            Cy_SysLib_DelayUs(1U);
            guardCnt++;
        }
        if (ctrlState.ac.state != STL_ADC_TEST_AC_DAC_STATE)
        {
            adc_res = SELFTEST_ADC_ERR_AC_TIMEOUT;
            status = ERROR_STATUS;
        }
        /* Clear ADC channel status */
        Cy_AutAnalog_SAR_ClearMuxChanResultStatus(STL_ADC_TEST_SAR_IDX, chanMask);
        /* Set and check dac code */
        Cy_AutAnalog_DAC_WriteNextSample(STL_ADC_TEST_DAC_IDX, expected_res);
        dac_code = Cy_AutAnalog_DAC_ReadNextSample(STL_ADC_TEST_DAC_IDX);
        if (dac_code != expected_res)
        {
            adc_res = SELFTEST_ADC_ERR_DAC;
            status = ERROR_STATUS;
        }
    }

    if (OK_STATUS == status)
    {
        /* Switch state via FW trigger, start ADC convertion*/
        Cy_AutAnalog_FwTrigger(STL_ADC_TEST_FW_TRIGGER);
        guardCnt = 0U;
        /* Wait for the AC stop triggered by the end of ADC convertion*/
        while (Cy_AutAnalog_IsBusy() && (guardCnt < STL_ADC_TEST_AC_TIMEOUT_US))
        {
            Cy_SysLib_DelayUs(1U);
            guardCnt++;
        }
        if (Cy_AutAnalog_IsBusy())
        {
            adc_res = SELFTEST_ADC_ERR_AC_TIMEOUT;
            status = ERROR_STATUS;
        }
    }

    if (OK_STATUS == status)
    {
        /* Check ADC channel status mask*/
        if (chanMask != (Cy_AutAnalog_SAR_GetMuxChanResultStatus(STL_ADC_TEST_SAR_IDX) & chanMask))
        {
            adc_res = SELFTEST_ADC_ERR_RESULT_TIMEOUT;
            status = ERROR_STATUS;
        }
        else
        {
            adc_res = Cy_AutAnalog_SAR_ReadResult(STL_ADC_TEST_SAR_IDX, CY_AUTANALOG_SAR_INPUT_MUX,
                                                  STL_ADC_TEST_SAR_CH);

            #if ERROR_IN_ADC
            adc_res += 2*accuracy;
            #endif
        }
    }

    if (OK_STATUS == status)
    {
        if ((adc_res < (expected_res - accuracy)) || (adc_res > (expected_res + accuracy)))
        {
            status = ERROR_STATUS;
        }
    }

    /* Disable again before restoring the user configuration, regardless of the test outcome */
    if (!SelfTest_Adc_Disable())
    {
        /* Do not re-initialize a block that is still powering down */
        adc_res = SELFTEST_ADC_ERR_PWR_DN;
        status = ERROR_STATUS;
    }
    else if (NULL != user_setup)
    {
        Cy_AutAnalog_Enable();
        Cy_SysLib_DelayUs(STL_ADC_TEST_POWERUP_US);

        if ((uint32_t)CY_AUTANALOG_SUCCESS != Cy_AutAnalog_Init(user_setup))
        {
            adc_res = SELFTEST_ADC_ERR_CFG_RESTORE;
            status = ERROR_STATUS;
        }
        else
        {
            Cy_AutAnalog_SetInterruptMask(savedIntrMask);
            Cy_AutAnalog_FIFO_SetInterruptMask(0U, savedFifoIntrMask);
        }
    }

    if (measured != NULL)
    {
        *measured = adc_res;
    }
    return status;
}


#endif /* defined(CLASSB_SELF_TEST_ADC) && defined(CY_IP_MXS22LPPASS) */


#if defined(CLASSB_SELF_TEST_ADC) && (defined(CY_IP_MXS40PASS_CTB) || defined(CY_IP_M0S8PASS4A_CTB))
/*****************************************************************************
* Function Name: SelfTests_Opamp
******************************************************************************
*
* Performs OPAMP test and verifies if the measured voltage is in the accuracy range.
*
*
* \param sar_base
* The pointer to a SAR ADC instance.
* \param expected_res
* If count_to_mV = 1 => Expected result in mV, else Expected result in counts.
* \param accuracy
* Accuracy in count ANALOG_OPAMP_ACCURACY
* \param opamp_in_channel
* Channel number where the OPAMP output is read.
* \param count_to_mV
* 1 = convert the count to mV.(take more time)
*
* \return
*  0 - Test passed <br>
*  1 - Test failed
*
*****************************************************************************/
uint8_t SelfTests_Opamp(SAR_Type* sar_base, int16_t expected_res, int16_t accuracy,
                        uint32_t opamp_in_channel, bool count_to_mV)
{
    int16_t adc_res = 0;
    uint16_t guardCnt;
    uint8_t ret = ERROR_STATUS;


    /* Start ADC conversion */
    Cy_SAR_StartConvert(sar_base, CY_SAR_START_CONVERT_SINGLE_SHOT);

    /* Wait for the end of conversion using a guard interval > ADC conversion time */
    guardCnt = 0u;
    do
    {
        guardCnt++;
        Cy_SysLib_DelayUs(1u);
    } while((Cy_SAR_IsEndConversion(sar_base,
                                    CY_SAR_RETURN_STATUS) != CY_SAR_SUCCESS) &&
            (guardCnt < ADC_TEST_CON_TIME_uS));

    /* Check if timeout */
    if (guardCnt < ADC_TEST_CON_TIME_uS)
    {
        /* Read the value from ADC */
        adc_res = Cy_SAR_GetResult16(sar_base, opamp_in_channel);

        if (count_to_mV)
        {
            adc_res = Cy_SAR_CountsTo_mVolts(sar_base, opamp_in_channel, adc_res);
        }

        #if (ANALOG_TEST_VREF == ANALOG_TEST_VREF_CSD_IDAC)
        if (adc_res > stlAnalog_dacOffset)
        {
            adc_res = adc_res - stlAnalog_dacOffset;
        }
        #endif /* ANALOG_TEST_VREF == ANALOG_TEST_VREF_CSD_IDAC */
        #if (ERROR_IN_OPAMP == 1)
        adc_res = 0xFFFF;
        #endif /* ERROR_IN_OPAMP == 1 */

        ret = OK_STATUS;
    }

    /* Check that the measured results are in the range */
    if (ret == OK_STATUS)
    {
        if ((adc_res < (expected_res - accuracy)) || (adc_res > (expected_res + accuracy)))
        {
            ret = ERROR_STATUS;
        }
    }

    return ret;
}


#endif /* defined(CLASSB_SELF_TEST_OPAMP) */


#if defined(CLASSB_SELF_TEST_OPAMP) && defined(CY_IP_MXS22LPPASS)
/** Delay around the Autonomous Analog disable, uS */
#define SELFTEST_OPAMP_OFF_DELAY_US         (100U)
/** Guard time for the switched digital supply to report power-down after disable, uS */
#define SELFTEST_OPAMP_OFF_TIMEOUT_US       (1000U)
/** Delay between starting the Autonomous Controller and polling its status, uS (0 = none) */
#define SELFTEST_OPAMP_AC_START_DELAY_US    (50U)
/** Delay for the LPPASS analog blocks to power up after enable, uS */
#define SELFTEST_OPAMP_POWERUP_US           (250U)
/** Guard time for the Autonomous Controller to reach its stop state, uS */
#define SELFTEST_OPAMP_AC_TIMEOUT_US        (5000U)
/* Values reported through "measured" when no result was obtained (-1 is reserved for "not run") */
#define SELFTEST_OPAMP_ERR_CONFIG           (-2)
#define SELFTEST_OPAMP_ERR_DAC              (-3)
#define SELFTEST_OPAMP_ERR_AC_TIMEOUT       (-4)
#define SELFTEST_OPAMP_ERR_RESULT_TIMEOUT   (-5)
#define SELFTEST_OPAMP_ERR_POWER_DOWN       (-6)

typedef enum
{
    SELFTEST_OPAMP_MODE_BUFFER = 0,
    SELFTEST_OPAMP_MODE_PGA = 1
} selftest_opamp_mode_t;

typedef struct
{
    uint32_t saved_intr_mask;
    uint32_t saved_fifo_intr_mask;
    bool restore_requested;
    bool can_restore;
} selftest_opamp_restore_state_t;

static bool SelfTest_Opamp_WaitAcStopped(void);
static bool SelfTest_Opamp_Disable(void);
static bool SelfTest_Opamp_WaitResult(uint16_t chanMask);
static bool SelfTest_Opamp_RestoreUserSetup(const cy_stc_autanalog_t* user_setup,
                                            const selftest_opamp_restore_state_t* restore_state);
static uint8_t SelfTest_Opamp_Measure(uint8_t opampIdx, int16_t dac_code,
                                      int16_t expected_res, int16_t accuracy,
                                      const cy_stc_autanalog_t* test_setup,
                                      selftest_opamp_mode_t mode,
                                      int32_t* measured);

/*****************************************************************************
* Function Name: SelfTest_Opamp_Disable
******************************************************************************
*
* Summary:
*  Disables the Autonomous Analog and waits until its switched digital supply
*  is reported off, so that the next enable starts from a cleared block and
*  the new configuration is not wiped by a late power-down.
*
* return:
*  true  - Switched digital supply reported off
*  false - Guard time expired, the block must not be re-enabled
*
*****************************************************************************/
static bool SelfTest_Opamp_Disable(void)
{
    uint32_t guardCnt = 0U;

    Cy_AutAnalog_Disable();

    while ((0U != _FLD2VAL(ACTRLR_PWR_STATUS_SW_OK, AUTANALOG_AC_PWR_STATUS(ACTRLR_BASE))) &&
           (guardCnt < SELFTEST_OPAMP_OFF_TIMEOUT_US))
    {
        Cy_SysLib_DelayUs(1U);
        guardCnt++;
    }

    Cy_SysLib_DelayUs(SELFTEST_OPAMP_OFF_DELAY_US);

    return (0U == _FLD2VAL(ACTRLR_PWR_STATUS_SW_OK, AUTANALOG_AC_PWR_STATUS(ACTRLR_BASE)));
}


/*****************************************************************************
* Function Name: SelfTest_Opamp_WaitAcStopped
******************************************************************************
*
* Summary:
*  Waits until the Autonomous Controller stops or the guard time expires.
*
* return:
*  true  - Autonomous Controller stopped
*  false - Guard time expired
*
*****************************************************************************/
static bool SelfTest_Opamp_WaitAcStopped(void)
{
    uint32_t guardCnt = 0U;

    while (Cy_AutAnalog_IsBusy() && (guardCnt < SELFTEST_OPAMP_AC_TIMEOUT_US))
    {
        Cy_SysLib_DelayUs(1U);
        guardCnt++;
    }

    return !Cy_AutAnalog_IsBusy();
}


/*****************************************************************************
* Function Name: SelfTest_Opamp_WaitResult
******************************************************************************
*
* Summary:
*  Waits for a new conversion result on the given SAR MUX channel or until
*  ADC_TEST_CON_TIME_uS expires.
*
* Parameters:
*  uint16_t chanMask - The SAR MUX channel mask.
*
* return:
*  true  - New result available
*  false - Guard time expired
*
*****************************************************************************/
static bool SelfTest_Opamp_WaitResult(uint16_t chanMask)
{
    uint32_t guardCnt = 0U;

    while ((chanMask != (Cy_AutAnalog_SAR_GetMuxChanResultStatus(STL_OPAMP_TEST_SAR_IDX) & chanMask)) &&
           (guardCnt < ADC_TEST_CON_TIME_uS))
    {
        Cy_SysLib_DelayUs(1U);
        guardCnt++;
    }

    return (chanMask == (Cy_AutAnalog_SAR_GetMuxChanResultStatus(STL_OPAMP_TEST_SAR_IDX) & chanMask));
}


/*****************************************************************************
* Function Name: SelfTest_Opamp_Measure
******************************************************************************
*
* Summary:
*  Powers up the Autonomous Analog with the opamp test configuration,
*  reads the selected opamp output and checks it against the accepted range.
*
* Parameters:
*  uint8_t opampIdx - The opamp index.
*  int16_t dac_code - The DAC stimulus code; used in Buffer mode.
*  int16_t expected_res - Expected result in counts.
*  int16_t accuracy - Accuracy in counts.
*  const cy_stc_autanalog_t* test_setup - Autonomous Analog configuration to load.
*  selftest_opamp_mode_t mode - Selects Buffer or PGA stimulus behavior.
*  int32_t* measured - Receives the measured counts.
*
* return:
*  OK_STATUS - Test passed
*  ERROR_STATUS - Test failed or could not be run
*
*****************************************************************************/
static uint8_t SelfTest_Opamp_Measure(uint8_t opampIdx, int16_t dac_code,
                                      int16_t expected_res, int16_t accuracy,
                                      const cy_stc_autanalog_t* test_setup,
                                      selftest_opamp_mode_t mode,
                                      int32_t* measured)
{
    const uint16_t chanMask = (uint16_t)(1UL << opampIdx);
    int32_t adc_res;

    /* Select the opamp: mux0Sel is the only per-opamp difference in the config */
    stl_opamp_test_adc_seq_lp_cfg[0U].mux0Sel = opampIdx;

    if (SELFTEST_OPAMP_MODE_BUFFER == mode)
    {
        stl_opamp_test_dac_lut[STL_OPAMP_TEST_DAC_SAMPLE_IDX] = dac_code;
    }

    Cy_AutAnalog_Enable();
    Cy_SysLib_DelayUs(SELFTEST_OPAMP_POWERUP_US);

    if ((uint32_t)CY_AUTANALOG_SUCCESS != Cy_AutAnalog_Init(test_setup))
    {
        *measured = SELFTEST_OPAMP_ERR_CONFIG;
        return ERROR_STATUS;
    }

    if ((SELFTEST_OPAMP_MODE_BUFFER == mode) &&
        (dac_code != Cy_AutAnalog_DAC_Data_ReadSample(STL_OPAMP_TEST_DAC_IDX,
                                                      STL_OPAMP_TEST_DAC_SAMPLE_IDX)))
    {
        *measured = SELFTEST_OPAMP_ERR_DAC;
        return ERROR_STATUS;
    }

    Cy_AutAnalog_RunControllerState(STL_OPAMP_TEST_AC_ENTRY_STATE);
    Cy_SysLib_DelayUs(SELFTEST_OPAMP_AC_START_DELAY_US);

    /* The AC stops once the blocks are ready and the first scan is done; the SAR keeps converting */
    if (!SelfTest_Opamp_WaitAcStopped())
    {
        *measured = SELFTEST_OPAMP_ERR_AC_TIMEOUT;
        return ERROR_STATUS;
    }

    /* Drop older results so the sample below is fresh */
    Cy_AutAnalog_SAR_ClearMuxChanResultStatus(STL_OPAMP_TEST_SAR_IDX, chanMask);
    if (!SelfTest_Opamp_WaitResult(chanMask))
    {
        *measured = SELFTEST_OPAMP_ERR_RESULT_TIMEOUT;
        return ERROR_STATUS;
    }

    adc_res = Cy_AutAnalog_SAR_ReadResult(STL_OPAMP_TEST_SAR_IDX, CY_AUTANALOG_SAR_INPUT_MUX, opampIdx);

    #if (ERROR_IN_OPAMP == 1)
    adc_res = 0xFFFF;
    #endif /* ERROR_IN_OPAMP == 1 */

    *measured = adc_res;

    if ((adc_res < ((int32_t)expected_res - (int32_t)accuracy)) ||
        (adc_res > ((int32_t)expected_res + (int32_t)accuracy)))
    {
        return ERROR_STATUS;
    }

    return OK_STATUS;
}


/*****************************************************************************
* Function Name: SelfTest_Opamp_Run
******************************************************************************
*
* Summary:
*  Runs the requested OPAMP input points and reports whether the application
*  Autonomous Analog block can safely be restored by the caller.
*
* Parameters:
*  uint32_t opamp_idx - The opamp index (0..SELFTEST_AUTANALOG_OPAMP_NUM - 1).
*  const stl_opamp_test_point_t points[] - DAC code, expected SAR result, and
*                                          allowed deviation for each point.
*  int32_t measured[] - Receives the result for each point; may be NULL.
*  selftest_opamp_restore_state_t* restore_state - Receives the interrupt masks
*                      and whether it is safe for the caller to restore the block.
*  selftest_opamp_mode_t mode - Selects Buffer or PGA test behavior.
*
* return:
*  OK_STATUS - All points passed
*  ERROR_BAD_PARAM - Invalid arguments or index
*  ERROR_STATUS - A point failed, the test could not be run, or the block did
*                 not power down
*
*****************************************************************************/
static uint8_t SelfTest_Opamp_Run(uint32_t opamp_idx,
                                  const stl_opamp_test_point_t* points,
                                  uint32_t point_count,
                                  int32_t* measured,
                                  const cy_stc_autanalog_t* test_setup,
                                  selftest_opamp_mode_t mode,
                                  selftest_opamp_restore_state_t* restore_state)
{
    uint8_t ret = ERROR_BAD_PARAM;
    uint32_t point_idx;
    bool args_ok = true;

    restore_state->saved_intr_mask = 0U;
    restore_state->saved_fifo_intr_mask = 0U;
    restore_state->can_restore = false;

    if (NULL != measured)
    {
        for (point_idx = 0U; (point_idx < point_count) &&
             (point_idx < SELFTEST_AUTANALOG_OPAMP_TEST_POINTS);
             point_idx++)
        {
            measured[point_idx] = -1;
        }
    }

    if ((0U == point_count) ||
        (point_count > SELFTEST_AUTANALOG_OPAMP_TEST_POINTS) ||
        (opamp_idx >= SELFTEST_AUTANALOG_OPAMP_NUM) || (NULL == points) ||
        (NULL == test_setup) ||
        ((2U == point_count) &&
         (points[0U].dac_code == points[1U].dac_code)))
    {
        args_ok = false;
    }

    for (point_idx = 0U; args_ok && (point_idx < point_count); point_idx++)
    {
        if ((points[point_idx].dac_code < 0) ||
            (points[point_idx].dac_code > (int16_t)SELFTEST_AUTANALOG_OPAMP_DAC_MAX_CODE) ||
            (points[point_idx].expected_res < 0) ||
            (points[point_idx].accuracy < 0))
        {
            args_ok = false;
        }
    }

    if (args_ok)
    {
        ret = ERROR_STATUS;

        if (restore_state->restore_requested)
        {
            /* Run-time masks are not part of the configuration structure and are cleared by the disable */
            restore_state->saved_intr_mask = Cy_AutAnalog_GetInterruptMask();
            restore_state->saved_fifo_intr_mask = Cy_AutAnalog_FIFO_GetInterruptMask(0U);
        }

        /* Start from a cleared block regardless of what the caller left running */
        if (!SelfTest_Opamp_Disable())
        {
            if (NULL != measured)
            {
                measured[0U] = SELFTEST_OPAMP_ERR_POWER_DOWN;
            }
        }
        else
        {
            restore_state->can_restore = true;
            ret = OK_STATUS;

            for (point_idx = 0U; point_idx < point_count; point_idx++)
            {
                if (OK_STATUS == ret)
                {
                    int32_t adc_res = -1;

                    ret = SelfTest_Opamp_Measure((uint8_t)opamp_idx,
                                                 points[point_idx].dac_code,
                                                 points[point_idx].expected_res,
                                                 points[point_idx].accuracy, test_setup, mode,
                                                 &adc_res);
                    if (NULL != measured)
                    {
                        measured[point_idx] = adc_res;
                    }

                    if (!SelfTest_Opamp_Disable())
                    {
                        ret = ERROR_STATUS;
                        restore_state->can_restore = false;
                        if (NULL != measured)
                        {
                            measured[point_idx] = SELFTEST_OPAMP_ERR_POWER_DOWN;
                        }
                    }
                }
            }
        }
    }

    return ret;
}


static bool SelfTest_Opamp_RestoreUserSetup(const cy_stc_autanalog_t* user_setup,
                                            const selftest_opamp_restore_state_t* restore_state)
{
    bool restored = false;

    if (restore_state->can_restore && (NULL != user_setup))
    {
        Cy_AutAnalog_Enable();
        Cy_SysLib_DelayUs(SELFTEST_OPAMP_POWERUP_US);

        if ((uint32_t)CY_AUTANALOG_SUCCESS == Cy_AutAnalog_Init(user_setup))
        {
            Cy_AutAnalog_SetInterruptMask(restore_state->saved_intr_mask);
            Cy_AutAnalog_FIFO_SetInterruptMask(0U, restore_state->saved_fifo_intr_mask);
            restored = true;
        }
        else
        {
            (void)SelfTest_Opamp_Disable();
        }
    }

    return restored;
}


uint8_t SelfTests_Opamp_Buffer(uint32_t opamp_idx,
                               const stl_opamp_test_point_t points[SELFTEST_AUTANALOG_OPAMP_TEST_POINTS],
                               int32_t measured[SELFTEST_AUTANALOG_OPAMP_TEST_POINTS],
                               const cy_stc_autanalog_t* user_setup)
{
    selftest_opamp_restore_state_t restore_state =
    {
        .restore_requested = (NULL != user_setup),
    };
    uint8_t ret = SelfTest_Opamp_Run(opamp_idx, points,
                                     SELFTEST_AUTANALOG_OPAMP_TEST_POINTS, measured,
                                     &stl_opamp_test_init, SELFTEST_OPAMP_MODE_BUFFER,
                                     &restore_state);

    if ((NULL != user_setup) && restore_state.can_restore)
    {
        if (!SelfTest_Opamp_RestoreUserSetup(user_setup, &restore_state))
        {
            ret = ERROR_STATUS;
        }
    }

    return ret;
}


uint8_t SelfTests_Opamp_PGA(uint32_t opamp_idx,
                            const stl_opamp_pga_test_point_t* point,
                            int32_t* measured,
                            const cy_stc_autanalog_t* user_setup)
{
    stl_opamp_test_point_t test_point;
    selftest_opamp_restore_state_t restore_state =
    {
        .restore_requested = (NULL != user_setup),
    };
    int32_t accuracy;
    uint32_t state_idx;
    uint8_t ret = ERROR_BAD_PARAM;

    if (NULL != measured)
    {
        *measured = -1;
    }

    if ((opamp_idx < SELFTEST_AUTANALOG_OPAMP_NUM) && (NULL != point) &&
        (point->expected_res > 0) &&
        (point->accuracy_percent <= SELFTEST_AUTANALOG_OPAMP_PGA_PERCENT_SCALE) &&
        ((CY_AUTANALOG_STT_CTB_OA_GAIN_2_00 == point->gain) ||
         (CY_AUTANALOG_STT_CTB_OA_GAIN_4_00 == point->gain)))
    {
        for (state_idx = 0U; state_idx < STL_OPAMP_PGA_TEST_CTB_ON_STT_ROW_COUNT; state_idx++)
        {
            stl_opamp_pga_test_ctb_0_stt[state_idx].gainOpamp0 = point->gain;
            stl_opamp_pga_test_ctb_0_stt[state_idx].gainOpamp1 = point->gain;
            stl_opamp_pga_test_ctb_1_stt[state_idx].gainOpamp0 = point->gain;
            stl_opamp_pga_test_ctb_1_stt[state_idx].gainOpamp1 = point->gain;
        }

        accuracy = ((int32_t)point->expected_res * (int32_t)point->accuracy_percent) /
                   (int32_t)SELFTEST_AUTANALOG_OPAMP_PGA_PERCENT_SCALE;
        test_point.dac_code = 0;
        test_point.expected_res = point->expected_res;
        test_point.accuracy = (int16_t)accuracy;

        ret = SelfTest_Opamp_Run(opamp_idx, &test_point, 1U, measured,
                                 &stl_opamp_pga_test_init, SELFTEST_OPAMP_MODE_PGA,
                                 &restore_state);

        if ((NULL != user_setup) && restore_state.can_restore)
        {
            if (!SelfTest_Opamp_RestoreUserSetup(user_setup, &restore_state))
            {
                ret = ERROR_STATUS;
            }
        }
    }

    return ret;
}


#endif /* defined(CLASSB_SELF_TEST_OPAMP) && defined(CY_IP_MXS22LPPASS) */


#if defined(CLASSB_SELF_TEST_PTCOMP) && defined(CY_IP_MXS22LPPASS)
/** Delay around the Autonomous Analog disable, uS */
#define SELFTEST_PTCOMP_OFF_DELAY_US        (100U)
/** Guard time for the switched digital supply to report power-down after disable, uS (0 = skip) */
#define SELFTEST_PTCOMP_OFF_TIMEOUT_US      (1000U)
/** Delay between starting the Autonomous Controller and polling its status, uS (0 = none) */
#define SELFTEST_PTCOMP_AC_START_DELAY_US   (50U)
/** Delay for the LPPASS analog blocks to power up after enable, uS */
#define SELFTEST_PTCOMP_POWERUP_US          (250U)
/** Guard time for the Autonomous Controller to reach its stop state, uS */
#define SELFTEST_PTCOMP_AC_TIMEOUT_US       (5000U)
/* Values reported through "measured" when no result was obtained */
#define SELFTEST_PTCOMP_ERR_NOT_RUN         (-1)
#define SELFTEST_PTCOMP_ERR_CONFIG          (-2)
#define SELFTEST_PTCOMP_ERR_AC_TIMEOUT      (-3)

static void SelfTest_PtComp_Disable(void);
static bool SelfTest_PtComp_WaitAcStopped(void);
static void SelfTest_PtComp_Prepare(uint8_t compIdx, bool high);
static uint8_t SelfTest_PtComp_Measure(uint8_t compIdx, bool high, int32_t* measured);

/*****************************************************************************
* Function Name: SelfTest_PtComp_Disable
******************************************************************************
*
* Summary:
*  Disables the Autonomous Analog and waits until its switched digital supply
*  is reported off, so that the next enable starts from a cleared block and
*  the new configuration is not wiped by a late power-down.
*
*****************************************************************************/
static void SelfTest_PtComp_Disable(void)
{
    uint32_t guardCnt = 0U;

    Cy_AutAnalog_Disable();

    while ((0U != _FLD2VAL(ACTRLR_PWR_STATUS_SW_OK, AUTANALOG_AC_PWR_STATUS(ACTRLR_BASE))) &&
           (guardCnt < SELFTEST_PTCOMP_OFF_TIMEOUT_US))
    {
        Cy_SysLib_DelayUs(1U);
        guardCnt++;
    }

    Cy_SysLib_DelayUs(SELFTEST_PTCOMP_OFF_DELAY_US);
}


/*****************************************************************************
* Function Name: SelfTest_PtComp_WaitAcStopped
******************************************************************************
*
* Summary:
*  Waits until the Autonomous Controller stops or the guard time expires.
*
* return:
*  true  - Autonomous Controller stopped
*  false - Guard time expired
*
*****************************************************************************/
static bool SelfTest_PtComp_WaitAcStopped(void)
{
    uint32_t guardCnt = 0U;

    while (Cy_AutAnalog_IsBusy() && (guardCnt < SELFTEST_PTCOMP_AC_TIMEOUT_US))
    {
        Cy_SysLib_DelayUs(1U);
        guardCnt++;
    }

    return !Cy_AutAnalog_IsBusy();
}


/*****************************************************************************
* Function Name: SelfTest_PtComp_Prepare
******************************************************************************
*
* Summary:
*  Selects the comparator under test and sets the PRB taps of every
*  PRB-controlled state in the State Transition Table so that the comparator
*  output resembles the expected value. Must be called before the test
*  configuration is loaded.
*
* Parameters:
*  uint8_t compIdx - The comparator under test, only it is enabled.
*  bool high - true: PRB output on the non-inverting input is above the other
*              one (comparator high), false: below (comparator low).
*
*****************************************************************************/
static void SelfTest_PtComp_Prepare(uint8_t compIdx, bool high)
{
    const uint8_t ninvPrbIdx =
        (CY_AUTANALOG_PTCOMP_COMP_PRB_OUT1 ==
         stl_ptcomp_test_ptc_dyn_cfg[STL_PTCOMP_TEST_DYN_IDX].ninvInpMux) ? 1U : 0U;
    const cy_en_autanalog_prb_tap_t ninvTap = high ? STL_PTCOMP_TEST_TAP_HIGH : STL_PTCOMP_TEST_TAP_LOW;
    const cy_en_autanalog_prb_tap_t invTap  = high ? STL_PTCOMP_TEST_TAP_LOW : STL_PTCOMP_TEST_TAP_HIGH;
    const cy_en_autanalog_prb_tap_t tap0 = (0U == ninvPrbIdx) ? ninvTap : invTap;
    const cy_en_autanalog_prb_tap_t tap1 = (0U == ninvPrbIdx) ? invTap : ninvTap;
    const uint32_t numStates = sizeof(stl_ptcomp_test_prb_stt) / sizeof(stl_ptcomp_test_prb_stt[0U]);

    for (uint32_t i = 0U; i < numStates; i++)
    {
        if (stl_ptcomp_test_prb_stt[i].unlock)
        {
            if (!stl_ptcomp_test_prb_stt[i].prbVref0Fw)
            {
                stl_ptcomp_test_prb_stt[i].prbVref0Tap = tap0;
            }
            if (!stl_ptcomp_test_prb_stt[i].prbVref1Fw)
            {
                stl_ptcomp_test_prb_stt[i].prbVref1Tap = tap1;
            }
        }

        if (stl_ptcomp_test_ptc_stt[i].unlock)
        {
            stl_ptcomp_test_ptc_stt[i].enableComp0 = (0U == compIdx);
            stl_ptcomp_test_ptc_stt[i].enableComp1 = (1U == compIdx);
        }
    }
}


/*****************************************************************************
* Function Name: SelfTest_PtComp_Measure
******************************************************************************
*
* Summary:
*  Powers up the Autonomous Analog with the PTComp test configuration, runs
*  the State Transition Table and reads the comparator output.
*
* Parameters:
*  uint8_t compIdx - The comparator under test.
*  bool high - Expected comparator output.
*  int32_t* measured - Receives the measured output (0 or 1) or a negative
*                      error value.
*
* return:
*  OK_STATUS - Measured output equals the expected one
*  ERROR_STATUS - Output differs or the test could not be run
*
*****************************************************************************/
static uint8_t SelfTest_PtComp_Measure(uint8_t compIdx, bool high, int32_t* measured)
{
    int32_t compOut;

    SelfTest_PtComp_Prepare(compIdx, high);

    Cy_AutAnalog_Enable();
    Cy_SysLib_DelayUs(SELFTEST_PTCOMP_POWERUP_US);

    if ((uint32_t)CY_AUTANALOG_SUCCESS != Cy_AutAnalog_Init(&stl_ptcomp_test_init))
    {
        *measured = SELFTEST_PTCOMP_ERR_CONFIG;
        return ERROR_STATUS;
    }

    Cy_AutAnalog_RunControllerState(STL_PTCOMP_TEST_AC_ENTRY_STATE);
    Cy_SysLib_DelayUs(SELFTEST_PTCOMP_AC_START_DELAY_US);

    /* The AC stops after the blocks are ready and the comparator has settled */
    if (!SelfTest_PtComp_WaitAcStopped())
    {
        *measured = SELFTEST_PTCOMP_ERR_AC_TIMEOUT;
        return ERROR_STATUS;
    }

    compOut = Cy_AutAnalog_PTComp_Read(STL_PTCOMP_TEST_PTC_IDX, compIdx) ? 1 : 0;

    #if ERROR_IN_PTCOMPARATOR
    compOut = (0 == compOut) ? 1 : 0;
    #endif /* ERROR_IN_PTCOMPARATOR */

    *measured = compOut;

    return ((0 != compOut) == high) ? OK_STATUS : ERROR_STATUS;
}


/*****************************************************************************
* Function Name: SelfTests_PTComparator
******************************************************************************
*
* Summary:
*  Performs the PTComp test: stops the Autonomous Analog, selects the PTComp
*  comparator, sets the PRB taps for the expected result, loads the test
*  configuration (two PRB outputs drive the comparator inputs), reads the
*  comparator output and verifies it.
*  Afterwards the Autonomous Analog is disabled and, if user_setup is
*  provided, re-initialized with it and its block and FIFO interrupt masks
*  are restored to the values they had before the call.
*
* Parameters:
*  uint8_t comp_idx - The comparator to test (0..SELFTEST_AUTANALOG_PTCOMP_NUM - 1).
*  uint8_t expected_res - Expected comparator output, ANALOG_COMP_RESULT1 (1)
*                         or ANALOG_COMP_RESULT2 (0). Any non-zero value is
*                         treated as 1.
*  int32_t* measured - Receives the measured output (0 or 1). Negative if no
*                      result was obtained: -1 not run (invalid comparator
*                      index), -2 power-up or configuration load failed, -3
*                      Autonomous Controller did not stop. May be NULL.
*  const cy_stc_autanalog_t* user_setup - The application Autonomous Analog
*                      configuration to restore after the test. NULL leaves
*                      the block disabled. When provided, the block must be
*                      enabled at the call so its interrupt masks can be read.
*
* return:
*  OK_STATUS - Test passed and the user configuration was restored
*  ERROR_STATUS - Test failed, invalid index, the test could not be run, or
*                 the user configuration could not be restored
*
*****************************************************************************/
uint8_t SelfTests_PTComparator(uint8_t comp_idx, uint8_t expected_res, int32_t* measured,
                               const cy_stc_autanalog_t* user_setup)
{
    uint8_t ret = ERROR_STATUS;
    int32_t compOut = SELFTEST_PTCOMP_ERR_NOT_RUN;
    uint32_t savedIntrMask = 0U;
    uint32_t savedFifoIntrMask = 0U;

    if (comp_idx < SELFTEST_AUTANALOG_PTCOMP_NUM)
    {
        if (NULL != user_setup)
        {
            /* Run-time masks are not part of the configuration structure and are cleared by the disable */
            savedIntrMask = Cy_AutAnalog_GetInterruptMask();
            savedFifoIntrMask = Cy_AutAnalog_FIFO_GetInterruptMask(0U);
        }

        /* Start from a cleared block regardless of what the caller left running */
        SelfTest_PtComp_Disable();

        ret = SelfTest_PtComp_Measure(comp_idx, 0U != expected_res, &compOut);

        SelfTest_PtComp_Disable();

        if (NULL != user_setup)
        {
            Cy_AutAnalog_Enable();
            Cy_SysLib_DelayUs(SELFTEST_PTCOMP_POWERUP_US);

            if ((uint32_t)CY_AUTANALOG_SUCCESS != Cy_AutAnalog_Init(user_setup))
            {
                ret = ERROR_STATUS;
            }
            else
            {
                Cy_AutAnalog_SetInterruptMask(savedIntrMask);
                Cy_AutAnalog_FIFO_SetInterruptMask(0U, savedFifoIntrMask);
            }
        }
    }

    if (NULL != measured)
    {
        *measured = compOut;
    }

    return ret;
}


#endif /* defined(CLASSB_SELF_TEST_PTCOMP) && defined(CY_IP_MXS22LPPASS) */


/*****************************************************************************
* Function Name: SelfTests_Comparator
******************************************************************************
* Summary:
*  Test Analog comparator using GPIO to connect to two voltage references on
*  AMUXBUS A and AMUXBUS B.
*
* Parameters:
*  LPCOMP_Type const* lpcomp_base - The low-power comparator registers
*     structure-pointer.
*  cy_en_lpcomp_channel_t lpcomp_channel - The low-power comparator channel number.
*  uint8_t expected_res - expected output of the Comparator. Use non-zero value when
*  expected that the positive input is greater than the negative input voltage.
* return:
*  0 - test pass
*  1 - test failed
*
* Theory:
*  This function uses the GPIO as a mux to feed AMUXBUS A then AMUXBUSB
*  into the comparator for testing.  The user must configure the comparator
*  input voltage before the self test.
*
*****************************************************************************/
#ifdef CLASSB_SELF_TEST_COMP
uint8_t SelfTests_Comparator(LPCOMP_Type const* lpcomp_base, cy_en_lpcomp_channel_t lpcomp_channel,
                             uint8_t expected_res)
{
    uint32_t compOut;
    uint8_t ret = OK_STATUS;

    /* Get the comparator result */
    compOut = Cy_LPComp_GetCompare(lpcomp_base, lpcomp_channel);

    #if ERROR_IN_COMPARATOR
    compOut = (compOut == 0) ? 1u : 0u;
    #endif

    /* Check the result */
    if (((expected_res == 0u) && (compOut != 0u)) ||
        ((expected_res != 0u) && (compOut == 0u)))
    {
        ret = ERROR_STATUS;
    }

    return ret;
}


#endif /* CLASSB_SELF_TEST_COMP defined */

#if defined(CY_IP_MXS40PASS_CTDAC)
/*****************************************************************************
* Function Name: SelfTests_DAC
******************************************************************************
*
* Summary:
*  Test DAC veriifies that the input to DAC and output from ADC are the same.
*  The digital input value to DAC maps to 1.5V
*
* Parameters:
*  CTDAC_Type* dacBase - The pointer to a structure that describes the DAC instance registers
*  SAR_Type* adcBase - The pointer to a structure that describes SAR ADC instance registers
*  uint32_t adcChannel - The SAR ADC channel number.
*
* return:
*  0 - test pass
*  1 - test failed
*
*****************************************************************************/
uint8_t SelfTests_DAC(CTDAC_Type* dacBase, SAR_Type* adcBase, uint32_t adcChannel)
{
    uint8_t  ret       = ERROR_STATUS;
    uint32_t adcResult = 0U;
    uint32_t dacInput  = DAC_INPUT;
    uint32_t deviation = (dacInput * DAC_ADC_OUTPUT_DEVIATION_PCT) / 100U;

    /* Set the DAC value  */
    Cy_CTDAC_SetValue(dacBase, (int32_t)dacInput);

    /* Start ADC conversion */
    Cy_SAR_StartConvert(adcBase, CY_SAR_START_CONVERT_CONTINUOUS);

    /* Wait for the end of conversion */
    do
    {
        Cy_SysLib_DelayUs(1U);
    } while((Cy_SAR_IsEndConversion(adcBase, CY_SAR_RETURN_STATUS) != CY_SAR_SUCCESS));
    /* Get the ADC output value */
    adcResult = (uint32_t)Cy_SAR_GetResult32(adcBase, adcChannel);
    #if (ERROR_IN_DAC == 1)
    adcResult = 0x1U;
    #endif /* ERROR_IN_DAC == 1 */

    /* Compare the result */
    if ((adcResult < (dacInput - deviation)) ||
        (adcResult > (dacInput + deviation)))
    {
        ret = ERROR_STATUS;
    }
    else
    {
        ret = OK_STATUS;
    }

    return ret;
}


#endif /* CY_IP_MXS40PASS_CTDAC defined */


#if defined(CY_IP_MXS40MCPASS) && (CY_IP_MXS40MCPASS_VERSION < 3u)
/*******************************************************************************
* Function Name: SelfTests_DAC_TrigIn
********************************************************************************
*
* Performs DAC test and verifies that input of DAC and output from ADC are same.
*
* Parameters :
* adc_channel -  The pointer to the ADC channel.
* dac_slice -  The pointer to DAC slice.
* dac_val -  The value to be loaded to the DAC register.
* expected_res - The channel expected result in ADC.
* accuracy -  Error tolerance
*
* Return :
*  0 - Test Passed
*  1 - Test Failed
*
*******************************************************************************/
/** DAC conversion time in test mode, uS */
#define DAC_TEST_CON_TIME_uS            (900u)
uint8_t SelfTests_DAC_TrigIn(uint32_t adc_channel, uint32_t dac_slice, uint32_t dac_val,
                             int16_t expected_res, int16_t accuracy, uint32_t adc_trig_in, uint32_t dac_trig_in)
{
    int16_t adc_res = 0;
    uint32_t result_status = 0;

    uint16_t guardCnt_ADC;
    uint16_t guardCnt_DAC;
    uint8_t ret = ERROR_STATUS;

    /* Start the HPPASS autonomous controller (AC) from state 0, do not wait for HPPASS block to be ready */
    if (CY_HPPASS_SUCCESS != Cy_HPPASS_AC_Start(0U, 0U))
    {
        CY_ASSERT(0);
    }

    /* Check the SAR ADC busy status */
    while (Cy_HPPASS_SAR_IsBusy())
    {
    }
    Cy_SysLib_Delay(100u);

    /* Set the DAC value */
    Cy_HPPASS_DAC_SetValue((uint8_t)dac_slice, (uint16_t)dac_val);

    /* Start DAC*/
    Cy_HPPASS_DAC_Start((uint8_t)dac_slice, CY_HPPASS_DAC_HW);

    /* Start DAC conversion */
    if (CY_HPPASS_SUCCESS != Cy_HPPASS_SetFwTrigger((uint8_t)dac_trig_in))
    {
        CY_ASSERT(0);
    }

    /* Wait for the end of conversion using a guard interval > ADC conversion time */
    guardCnt_DAC = 0u;
    do
    {
        guardCnt_DAC++;
        Cy_SysLib_DelayUs(1u);
    } while((Cy_HPPASS_DAC_IsBusy(0) == true) && (guardCnt_DAC < DAC_TEST_CON_TIME_uS));

    Cy_HPPASS_DAC_Stop((uint8_t)dac_slice);

    /* Start ADC conversion */
    if (CY_HPPASS_SUCCESS != Cy_HPPASS_SetFwTrigger((uint8_t)adc_trig_in))
    {
        CY_ASSERT(0);
    }

    /* Wait for the end of conversion using a guard interval > ADC conversion time */
    guardCnt_ADC = 0u;

    do
    {
        guardCnt_ADC++;
        result_status = Cy_HPPASS_SAR_Result_GetStatus();
    } while(((result_status & (1UL << adc_channel)) == 0U) && (guardCnt_ADC < ADC_TEST_CON_TIME_uS));

    /* Check if timeout */
    if ((guardCnt_ADC < ADC_TEST_CON_TIME_uS) && (guardCnt_ADC < DAC_TEST_CON_TIME_uS))
    {
        /* Get the channel data */
        adc_res = (int16_t)Cy_HPPASS_SAR_Result_ChannelRead((uint8_t)adc_channel);

        #if ERROR_IN_ADC
        adc_res += 2*ANALOG_ADC_ACCURACY;
        #endif
        ret = OK_STATUS;
    }

    /* Clear the result status */
    Cy_HPPASS_SAR_Result_ClearStatus(1UL << adc_channel);

    /* Check that the measured results are in the range */
    if (ret == OK_STATUS)
    {
        if ((adc_res < (expected_res - accuracy)) || (adc_res > (expected_res + accuracy)))
        {
            ret = ERROR_STATUS;
        }
    }

    return ret;
}


#endif /* defined(CY_IP_MXS40MCPASS) && (CY_IP_MXS40MCPASS_VERSION < 3u) */


#if defined(CLASSB_SELF_TEST_DAC) && defined(CY_IP_MXS22LPPASS)
#define SELFTEST_DAC_ERR_NOT_RUN (-1)
#define SELFTEST_DAC_ERR_PWR_DN (-2)
#define SELFTEST_DAC_ERR_CONFIG (-3)
#define SELFTEST_DAC_ERR_DAC (-4)
#define SELFTEST_DAC_ERR_AC_TIMEOUT (-5)
#define SELFTEST_DAC_ERR_RESULT_TIMEOUT (-6)
#define SELFTEST_DAC_ERR_CFG_RESTORE (-7)

/** Delay around the Autonomous Analog disable, uS */
#define STL_DAC_TEST_OFF_DELAY_US (100U)
/** Guard time for the switched digital supply to report power-down after disable, uS */
#define STL_DAC_TEST_PWR_DN_TIMEOUT_US (1000U)
/** Delay for the LPPASS analog blocks to power up after enable, uS */
#define STL_DAC_TEST_POWERUP_US (250U)
/** Guard time for the Autonomous Controller to reach a state or its stop state, uS */
#define STL_DAC_TEST_AC_TIMEOUT_US (5000U)

static bool SelfTest_Dac_Disable(void);

/*****************************************************************************
* Function Name: SelfTest_Dac_Disable
******************************************************************************
*
* Summary:
*  Disables the Autonomous Analog and waits until its switched digital supply
*  is reported off, so that the next enable starts from a cleared block and
*  the new configuration is not wiped by a late power-down.
*
* return:
*  true  - Switched digital supply reported off
*  false - Guard time expired, the block must not be re-enabled
*
*****************************************************************************/
static bool SelfTest_Dac_Disable(void)
{
    uint32_t guardCnt = 0U;

    Cy_AutAnalog_Disable();

    while ((0U != _FLD2VAL(ACTRLR_PWR_STATUS_SW_OK, AUTANALOG_AC_PWR_STATUS(ACTRLR_BASE))) &&
           (guardCnt < STL_DAC_TEST_PWR_DN_TIMEOUT_US))
    {
        Cy_SysLib_DelayUs(1U);
        guardCnt++;
    }

    Cy_SysLib_DelayUs(STL_DAC_TEST_OFF_DELAY_US);

    return (0U == _FLD2VAL(ACTRLR_PWR_STATUS_SW_OK, AUTANALOG_AC_PWR_STATUS(ACTRLR_BASE)));
}


/*****************************************************************************
* Function Name: SelfTests_DAC
******************************************************************************
*
* Summary:
*  Performs the DAC test for the Autonomous Analog (LPPASS) DAC: saves the
*  application's Autonomous Analog interrupt and FIFO interrupt masks, stops
*  the Autonomous Analog, loads the test configuration, writes expected_res
*  to the selected DAC, reads the DAC code back, measures the DAC output with
*  the SAR ADC MUX channel of the same index and verifies that the result is
*  in the accuracy range. Afterwards the Autonomous Analog is disabled and,
*  if user_setup is provided, re-initialized with it and its block and FIFO
*  interrupt masks are restored to the values they had before the call.
*
* Parameters:
*  uint8_t dac_idx - DAC under test, 0 .. SELFTEST_AUTANALOG_DAC_NUM - 1.
*  int32_t expected_res - DAC code to write and expected SAR result in counts.
*  int32_t accuracy - Accuracy in counts.
*  int32_t* measured - Receives the measured counts. Negative if no result
*                      was obtained: -1 not run, -2 the block did not power
*                      down (before loading the test configuration or before
*                      restoring user_setup), -3 configuration load
*                      failed, -4 DAC read-back mismatch, -5 Autonomous
*                      Controller did not reach the expected state or did
*                      not stop, -6 no new conversion result within the
*                      timeout, -7 the user configuration could not be
*                      restored. May be NULL.
*  const cy_stc_autanalog_t* user_setup - The application Autonomous
*                      Analog configuration to restore after the test. NULL
*                      leaves the block disabled. When provided, the block
*                      must be enabled at the call so its interrupt masks can
*                      be read.
*
* return:
*  OK_STATUS - Test passed and the user configuration was restored
*  ERROR_BAD_PARAM - dac_idx is out of range; the block is not touched and
*                    measured is set to -1
*  ERROR_STATUS - Test failed, the test could not be run, the block did not
*                 power down (it is then not re-enabled and the user
*                 configuration is not restored), or the user configuration
*                 could not be restored
*
*****************************************************************************/
uint8_t SelfTests_DAC(uint8_t dac_idx, int32_t expected_res, int32_t accuracy, int32_t* measured,
                      const cy_stc_autanalog_t* user_setup)
{
    uint16_t chanMask;
    uint32_t guardCnt;
    int32_t dac_code;
    int32_t adc_res = SELFTEST_DAC_ERR_NOT_RUN;
    uint8_t status = OK_STATUS;
    uint32_t savedIntrMask = 0U;
    uint32_t savedFifoIntrMask = 0U;

    if (dac_idx >= SELFTEST_AUTANALOG_DAC_NUM)
    {
        if (measured != NULL)
        {
            *measured = adc_res;
        }
        return ERROR_BAD_PARAM;
    }

    /* DACn is routed to SAR MUXn, so the DAC index is also the SAR MUX channel index */
    chanMask = (uint16_t)(1UL << dac_idx);
    stl_dac_test_adc_seq_lp_cfg[0U].mux0Sel = dac_idx;

    /* Attach only the DAC under test, so the other DAC is neither powered nor triggered */
    for (uint32_t dac = 0U; dac < SELFTEST_AUTANALOG_DAC_NUM; dac++)
    {
        stl_dac_test_cfg.dac[dac] = (dac == dac_idx) ? &stl_dac_test_dac_cfg : NULL;
        for (uint32_t row = 0U; row < (sizeof(stl_dac_test_stt) / sizeof(stl_dac_test_stt[0U])); row++)
        {
            stl_dac_test_stt[row].dac[dac] = (dac == dac_idx) ? &stl_dac_test_dac_stt[row] : NULL;
        }
    }

    if (NULL != user_setup)
    {
        /* Run-time masks are not part of the configuration structure and are cleared by the disable */
        savedIntrMask = Cy_AutAnalog_GetInterruptMask();
        savedFifoIntrMask = Cy_AutAnalog_FIFO_GetInterruptMask(0U);
    }

    /* Disable the Autonomous Analog to start from a cleared block regardless of what the caller left running */
    if (!SelfTest_Dac_Disable())
    {
        adc_res = SELFTEST_DAC_ERR_PWR_DN;
        status = ERROR_STATUS;
    }

    /* Load Autonomous Analog configuration */
    if (OK_STATUS == status)
    {
        Cy_AutAnalog_Enable();
        Cy_SysLib_DelayUs(STL_DAC_TEST_POWERUP_US);

        if ((uint32_t)CY_AUTANALOG_SUCCESS != Cy_AutAnalog_Init(&stl_dac_test_init))
        {
            adc_res = SELFTEST_DAC_ERR_CONFIG;
            status = ERROR_STATUS;
        }
    }

    if (OK_STATUS == status)
    {
        cy_stc_autanalog_state_t ctrlState;

        /* Start the Autonomous Controller and wait until it reaches the DAC state */
        Cy_AutAnalog_RunControllerState(STL_DAC_TEST_AC_ENTRY_STATE);
        guardCnt = 0U;
        (void)Cy_AutAnalog_GetControllerState(&ctrlState);
        while ((ctrlState.ac.state != STL_DAC_TEST_AC_DAC_STATE) && (guardCnt < STL_DAC_TEST_AC_TIMEOUT_US))
        {
            (void)Cy_AutAnalog_GetControllerState(&ctrlState);
            Cy_SysLib_DelayUs(1U);
            guardCnt++;
        }
        if (ctrlState.ac.state != STL_DAC_TEST_AC_DAC_STATE)
        {
            adc_res = SELFTEST_DAC_ERR_AC_TIMEOUT;
            status = ERROR_STATUS;
        }
    }

    if (OK_STATUS == status)
    {
        /* Clear ADC channel status */
        Cy_AutAnalog_SAR_ClearMuxChanResultStatus(STL_DAC_TEST_SAR_IDX, chanMask);
        /* Set and check dac code */
        Cy_AutAnalog_DAC_WriteNextSample(dac_idx, expected_res);
        dac_code = Cy_AutAnalog_DAC_ReadNextSample(dac_idx);
        if (dac_code != expected_res)
        {
            adc_res = SELFTEST_DAC_ERR_DAC;
            status = ERROR_STATUS;
        }
    }

    if (OK_STATUS == status)
    {
        /* Switch state via FW trigger, start ADC conversion */
        Cy_AutAnalog_FwTrigger(STL_DAC_TEST_FW_TRIGGER);
        guardCnt = 0U;
        /* Wait for the AC stop triggered by the end of the ADC conversion */
        while (Cy_AutAnalog_IsBusy() && (guardCnt < STL_DAC_TEST_AC_TIMEOUT_US))
        {
            Cy_SysLib_DelayUs(1U);
            guardCnt++;
        }
        if (Cy_AutAnalog_IsBusy())
        {
            adc_res = SELFTEST_DAC_ERR_AC_TIMEOUT;
            status = ERROR_STATUS;
        }
    }

    if (OK_STATUS == status)
    {
        /* Check ADC channel status mask */
        if (chanMask != (Cy_AutAnalog_SAR_GetMuxChanResultStatus(STL_DAC_TEST_SAR_IDX) & chanMask))
        {
            adc_res = SELFTEST_DAC_ERR_RESULT_TIMEOUT;
            status = ERROR_STATUS;
        }
        else
        {
            adc_res = Cy_AutAnalog_SAR_ReadResult(STL_DAC_TEST_SAR_IDX, CY_AUTANALOG_SAR_INPUT_MUX,
                                                  dac_idx);

            #if ERROR_IN_DAC
            adc_res += 2*accuracy;
            #endif
        }
    }

    if (OK_STATUS == status)
    {
        if ((adc_res < (expected_res - accuracy)) || (adc_res > (expected_res + accuracy)))
        {
            status = ERROR_STATUS;
        }
    }

    /* Disable again before restoring the user configuration, regardless of the test outcome */
    if (!SelfTest_Dac_Disable())
    {
        /* Do not re-initialize a block that is still powering down */
        adc_res = SELFTEST_DAC_ERR_PWR_DN;
        status = ERROR_STATUS;
    }
    else if (NULL != user_setup)
    {
        Cy_AutAnalog_Enable();
        Cy_SysLib_DelayUs(STL_DAC_TEST_POWERUP_US);

        if ((uint32_t)CY_AUTANALOG_SUCCESS != Cy_AutAnalog_Init(user_setup))
        {
            adc_res = SELFTEST_DAC_ERR_CFG_RESTORE;
            status = ERROR_STATUS;
        }
        else
        {
            Cy_AutAnalog_SetInterruptMask(savedIntrMask);
            Cy_AutAnalog_FIFO_SetInterruptMask(0U, savedFifoIntrMask);
        }
    }

    if (measured != NULL)
    {
        *measured = adc_res;
    }
    return status;
}


#endif /* defined(CLASSB_SELF_TEST_DAC) && defined(CY_IP_MXS22LPPASS) */


/* [] END OF FILE */
