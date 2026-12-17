/*******************************************************************************
* File Name: SelfTest_Analog_Dac_Cfg.h
*
* Description:
*  Autonomous Analog configuration used by the DAC self test on devices with
*  the LPPASS block. The objects are private to the test, so include this
*  header ONLY from SelfTest_Analog.c.
*
*  Naming uses the stl_dac_test prefix to keep the DAC configuration separate
*  from application-generated and other STL Autonomous Analog objects.
*
*  Test topology: DAC0 -> SAR ADC MUX0 and DAC1 -> SAR ADC MUX1, LP sequencer,
*  single scan per trigger (the sequencer stops after the scan).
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
*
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
#if !defined(SELFTEST_ANALOG_DAC_CFG_H)
#define SELFTEST_ANALOG_DAC_CFG_H

#include "SelfTest_Analog.h"

#if defined(CLASSB_SELF_TEST_DAC) && defined(CY_IP_MXS22LPPASS)

#define STL_DAC_TEST_SAR_IDX        (0U)
#define STL_DAC_TEST_AC_ENTRY_STATE (0U)
#define STL_DAC_TEST_AC_DAC_STATE   (1U)
#define STL_DAC_TEST_FW_TRIGGER     (CY_AUTANALOG_FW_TRIGGER0)

/* ---- Autonomous Controller ---- */
static cy_en_autanalog_ac_out_trigger_mask_t stl_dac_test_ac_out_trig_mask[] =
{
    CY_AUTANALOG_AC_OUT_TRIG_MASK_EMPTY,
    CY_AUTANALOG_AC_OUT_TRIG_MASK_EMPTY,
    CY_AUTANALOG_AC_OUT_TRIG_MASK_EMPTY,
    CY_AUTANALOG_AC_OUT_TRIG_MASK_EMPTY,
    CY_AUTANALOG_AC_OUT_TRIG_MASK_EMPTY,
    CY_AUTANALOG_AC_OUT_TRIG_MASK_EMPTY,
    CY_AUTANALOG_AC_OUT_TRIG_MASK_EMPTY,
    CY_AUTANALOG_AC_OUT_TRIG_MASK_EMPTY,
};

static cy_stc_autanalog_ac_t stl_dac_test_ac_cfg =
{
    .gpioOutEn  = CY_AUTANALOG_STT_AC_GPIO_OUT_DISABLED,
    .mask       =
    {
        &stl_dac_test_ac_out_trig_mask[0U],
        &stl_dac_test_ac_out_trig_mask[1U],
        &stl_dac_test_ac_out_trig_mask[2U],
        &stl_dac_test_ac_out_trig_mask[3U],
        &stl_dac_test_ac_out_trig_mask[4U],
        &stl_dac_test_ac_out_trig_mask[5U],
        &stl_dac_test_ac_out_trig_mask[6U],
        &stl_dac_test_ac_out_trig_mask[7U],
    },
    .timer      =
    {
        .enable = false,
        .clkSrc = CY_AUTANALOG_TIMER_CLK_LP,
        .period = 0U,
    },
};

/* 0: wait for the enabled blocks to settle; 1: wait for the AUTANALOG_IN0 trigger;
   2: wait for the SAR conversion; 3: stop */
static cy_stc_autanalog_stt_ac_t stl_dac_test_ac_stt[] =
{
    {
        .unlock = true,
        .lpMode = true,
        .condition = CY_AUTANALOG_STT_AC_CONDITION_BLOCK_READY,
        .action = CY_AUTANALOG_STT_AC_ACTION_WAIT_FOR,
        .branchState = 1U,
        .trigInt = false,
        .count = 0U,
        .unlockGpioOut = false,
        .gpioOut = CY_AUTANALOG_STT_AC_GPIO_OUT_DISABLED,
    },
    {
        .unlock = false,
        .lpMode = false,
        .condition = CY_AUTANALOG_STT_AC_CONDITION_TR_AUTANALOG_IN0,
        .action = CY_AUTANALOG_STT_AC_ACTION_WAIT_FOR,
        .branchState = 0U,
        .trigInt = false,
        .count = 0U,
        .unlockGpioOut = false,
        .gpioOut = CY_AUTANALOG_STT_AC_GPIO_OUT_DISABLED,
    },
    {
        .unlock = false,
        .lpMode = false,
        .condition = CY_AUTANALOG_STT_AC_CONDITION_SAR_DONE,
        .action = CY_AUTANALOG_STT_AC_ACTION_WAIT_FOR,
        .branchState = 0U,
        .trigInt = false,
        .count = 0U,
        .unlockGpioOut = false,
        .gpioOut = CY_AUTANALOG_STT_AC_GPIO_OUT_DISABLED,
    },
    {
        .unlock = false,
        .lpMode = false,
        .condition = (cy_en_autanalog_stt_ac_condition_t)CY_AUTANALOG_STT_AC_CONDITION_FALSE,
        .action = CY_AUTANALOG_STT_AC_ACTION_STOP,
        .branchState = 0U,
        .trigInt = false,
        .count = 0U,
        .unlockGpioOut = false,
        .gpioOut = CY_AUTANALOG_STT_AC_GPIO_OUT_DISABLED,
    },
};

/* ---- SAR ADC: MUX0 is connected to DAC0, MUX1 is connected to DAC1 ---- */
static cy_stc_autanalog_sar_mux_chan_t stl_dac_test_adc_mux_ch_cfg[] =
{
    {
        .posPin = CY_AUTANALOG_SAR_PIN_MUX_DAC0,
        .sign = false,
        .posCoeff = CY_AUTANALOG_SAR_CH_COEFF_DISABLED,
        .negPin = CY_AUTANALOG_SAR_PIN_MUX_VSSA,
        .buffBypass = true,
        .accShift = false,
        .negCoeff = CY_AUTANALOG_SAR_CH_COEFF_DISABLED,
        .muxLimit = CY_AUTANALOG_SAR_LIMIT_STATUS_DISABLED,
        .fifoSel = CY_AUTANALOG_FIFO_DISABLED,
    },
    {
        .posPin = CY_AUTANALOG_SAR_PIN_MUX_DAC1,
        .sign = false,
        .posCoeff = CY_AUTANALOG_SAR_CH_COEFF_DISABLED,
        .negPin = CY_AUTANALOG_SAR_PIN_MUX_VSSA,
        .buffBypass = true,
        .accShift = false,
        .negCoeff = CY_AUTANALOG_SAR_CH_COEFF_DISABLED,
        .muxLimit = CY_AUTANALOG_SAR_LIMIT_STATUS_DISABLED,
        .fifoSel = CY_AUTANALOG_FIFO_DISABLED,
    },
};

static cy_stc_autanalog_sar_sta_lp_t stl_dac_test_adc_sta_lp_cfg =
{
    .lpDiffEn     = false,
    .lpVref       = CY_AUTANALOG_SAR_VREF_VDDA_BY_2,
    .lpSampleTime =
    {
        31U, 0, 0, 0
    },
};

static cy_stc_autanalog_sar_sta_t stl_dac_test_adc_sta_cfg =
{
    .lpStaCfg      = &stl_dac_test_adc_sta_lp_cfg,
    .hsStaCfg      = NULL,
    .posBufPwr     = CY_AUTANALOG_SAR_BUF_PWR_OFF,
    .negBufPwr     = CY_AUTANALOG_SAR_BUF_PWR_OFF,
    .accMode       = CY_AUTANALOG_SAR_ACC_DISABLED,
    .startupCal    = CY_AUTANALOG_SAR_CAL_BOTH,
    .chanID        = false,
    .shiftMode     = false,
    .intMuxChan    =
    {
        &stl_dac_test_adc_mux_ch_cfg[0U],
        &stl_dac_test_adc_mux_ch_cfg[1U],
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
    .limitCond     =
    {
        NULL,
        NULL,
        NULL,
        NULL,
    },
    .muxResultMask = (uint16_t)(CY_AUTANALOG_SAR_CHAN_MASK_MUX0 | CY_AUTANALOG_SAR_CHAN_MASK_MUX1),
    .firResultMask = (uint8_t)CY_AUTANALOG_SAR_MASK_FIR_DISABLED,
};

/* One sequencer entry scans one MUX channel (the test sets mux0Sel to the DAC under test
   before loading the configuration) and the stop action ends the sequence */
static cy_stc_autanalog_sar_seq_tab_lp_t stl_dac_test_adc_seq_lp_cfg[] =
{
    {
        .chanEn = true,
        .mux0Sel = (uint8_t)CY_AUTANALOG_SAR_CHAN_CFG_MUX0,
        .sampleTimeEn = true,
        .sampleTime = CY_AUTANALOG_SAR_SAMPLE_TIME0,
        .accEn = false,
        .accCount = CY_AUTANALOG_SAR_ACC_CNT2,
        .calReq = CY_AUTANALOG_SAR_CAL_DISABLED,
        .nextAction = CY_AUTANALOG_SAR_NEXT_ACTION_STATE_STOP,
    },
};

static cy_stc_autanalog_sar_t stl_dac_test_adc_cfg =
{
    .sarStaCfg   = &stl_dac_test_adc_sta_cfg,
    .hsSeqTabNum = 0U,
    .hsSeqTabArr = NULL,
    .lpSeqTabNum = sizeof(stl_dac_test_adc_seq_lp_cfg) / sizeof(stl_dac_test_adc_seq_lp_cfg[0U]),
    .lpSeqTabArr = &stl_dac_test_adc_seq_lp_cfg[0U],
    .firNum      = 0U,
    .firCfg      = NULL,
    .fifoCfg     = NULL,
};

static cy_stc_autanalog_stt_sar_t stl_dac_test_adc_stt[] =
{
    {
        .unlock = true,
        .enable = true,
        .trigger = false,
        .entryState = 0U,
    },
    {
        .unlock = true,
        .enable = true,
        .trigger = false,
        .entryState = 0U,
    },
    {
        .unlock = true,
        .enable = true,
        .trigger = true,
        .entryState = 0U,
    },
    {
        .unlock = false,
        .enable = false,
        .trigger = false,
        .entryState = 0U,
    },
};

/* ---- DAC template shared by all DACs: only the DAC under test is attached to
   stl_dac_test_cfg.dac[] and stl_dac_test_stt[].dac[] by SelfTests_DAC() ---- */
static cy_stc_autanalog_dac_sta_t stl_dac_test_dac_sta_cfg =
{
    .lpDivDac     = 3U,
    .topology     = CY_AUTANALOG_DAC_TOPO_DIRECT_WITH_TRACK_HOLD_CAP,
    .vrefSel      = CY_AUTANALOG_DAC_VREF_VDDA,
    .deGlitch     = false,
    .bottomSel    = false,
    .disabledMode = false,
    .refBuffPwr   = CY_AUTANALOG_DAC_REF_BUF_PWR_OFF,
    .outBuffPwr   = CY_AUTANALOG_DAC_OUT_BUF_PWR_OFF,
    .sign         = false,
    .vrefMux      = CY_AUTANALOG_DAC_VREF_MUX_VBGR,
    .sampleTime   = 0U,
    .stepVal      = { 0U, 0U,    0U   },
    .deGlitchTime = 0U,
    .chCfg        =
    {
        NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
        NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    },
    .chLimitCfg   = { NULL, NULL,  NULL },
};

static cy_stc_autanalog_dac_t stl_dac_test_dac_cfg =
{
    .dacStaCfg = &stl_dac_test_dac_sta_cfg,
    .waveform  = NULL,
};

static cy_stc_autanalog_stt_dac_t stl_dac_test_dac_stt[] =
{
    {
        .unlock = true,
        .enable = true,
        .trigger = false,
        .channel = (uint8_t)CY_AUTANALOG_DAC_CHAN_CFG15,
        .direction = CY_AUTANALOG_DAC_DIRECTION_DISABLED,
    },
    {
        .unlock = true,
        .enable = true,
        .trigger = true,
        .channel = (uint8_t)CY_AUTANALOG_DAC_CHAN_CFG15,
        .direction = CY_AUTANALOG_DAC_DIRECTION_DISABLED,
    },
    {
        .unlock = true,
        .enable = true,
        .trigger = true,
        .channel = (uint8_t)CY_AUTANALOG_DAC_CHAN_CFG15,
        .direction = CY_AUTANALOG_DAC_DIRECTION_DISABLED,
    },
    {
        .unlock = false,
        .enable = false,
        .trigger = false,
        .channel = (uint8_t)CY_AUTANALOG_DAC_CHAN_CFG15,
        .direction = CY_AUTANALOG_DAC_DIRECTION_DISABLED,
    },
};

/* ---- Top level ---- */
static cy_stc_autanalog_cfg_t stl_dac_test_cfg =
{
    .prb    = NULL,
    .ac     = &stl_dac_test_ac_cfg,
    .ctb    =
    {
        NULL,
        NULL,
    },
    .ptcomp =
    {
        NULL,
    },
    .dac    =
    {
        NULL,
        NULL,
    },
    .sar    =
    {
        &stl_dac_test_adc_cfg,
    },
};

#define STL_DAC_TEST_STT_ROW(i) \
{ \
    .ac = &stl_dac_test_ac_stt[(i)], \
    .prb = NULL, \
    .ctb = { NULL, NULL }, \
    .ptcomp = { NULL }, \
    .dac = { NULL, NULL }, \
    .sar = { &stl_dac_test_adc_stt[(i)] }, \
}

static cy_stc_autanalog_stt_t stl_dac_test_stt[] =
{
    STL_DAC_TEST_STT_ROW(0U),
    STL_DAC_TEST_STT_ROW(1U),
    STL_DAC_TEST_STT_ROW(2U),
    STL_DAC_TEST_STT_ROW(3U),
};

static cy_stc_autanalog_t stl_dac_test_init =
{
    .configuration        = &stl_dac_test_cfg,
    .numSttEntries        = sizeof(stl_dac_test_stt) / sizeof(stl_dac_test_stt[0U]),
    .stateTransitionTable = &stl_dac_test_stt[0U],
};

#endif /* defined(CLASSB_SELF_TEST_DAC) && defined(CY_IP_MXS22LPPASS) */

#endif /* SELFTEST_ANALOG_DAC_CFG_H */

/* [] END OF FILE */
