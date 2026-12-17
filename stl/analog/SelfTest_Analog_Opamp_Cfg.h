/*******************************************************************************
* File Name: SelfTest_Analog_Opamp_Cfg.h
*
* Description:
*  Autonomous Analog configurations used by SelfTests_Opamp_Buffer() and
*  SelfTests_Opamp_PGA() on devices with the LPPASS block. The objects are
*  private to the tests, so include this header ONLY from SelfTest_Analog.c.
*
*  Buffer topology: DAC1 -> non-inverting input of all four opamps (gain 1).
*  PGA topology: PRB VBGR/TAP5 -> non-inverting input of the selected opamp.
*  Both route the opamp output to SAR MUX channel n (n = opamp index) and use
*  the LP sequencer in continuous mode.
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
#if !defined(SELFTEST_ANALOG_OPAMP_CFG_H)
#define SELFTEST_ANALOG_OPAMP_CFG_H

#include "SelfTest_Analog.h"

#if defined(CLASSB_SELF_TEST_OPAMP) && defined(CY_IP_MXS22LPPASS)

#define STL_OPAMP_TEST_SAR_IDX          (0U)
#define STL_OPAMP_TEST_DAC_IDX          (1U)
#define STL_OPAMP_TEST_DAC_SAMPLE_IDX   (0U)
#define STL_OPAMP_TEST_AC_ENTRY_STATE   (0U)


/* ---- Autonomous Controller ---- */
static cy_en_autanalog_ac_out_trigger_mask_t stl_opamp_test_ac_out_trig_mask[] =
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

static cy_stc_autanalog_ac_t stl_opamp_test_ac_cfg =
{
    .gpioOutEn  = CY_AUTANALOG_STT_AC_GPIO_OUT_DISABLED,
    .mask       =
    {
        &stl_opamp_test_ac_out_trig_mask[0U],
        &stl_opamp_test_ac_out_trig_mask[1U],
        &stl_opamp_test_ac_out_trig_mask[2U],
        &stl_opamp_test_ac_out_trig_mask[3U],
        &stl_opamp_test_ac_out_trig_mask[4U],
        &stl_opamp_test_ac_out_trig_mask[5U],
        &stl_opamp_test_ac_out_trig_mask[6U],
        &stl_opamp_test_ac_out_trig_mask[7U],
    },
    .timer      =
    {
        .enable = false,
        .clkSrc = CY_AUTANALOG_TIMER_CLK_LP,
        .period = 0U,
    },
};

/* 0: wait for the enabled blocks to settle; 1: wait for the first completed SAR scan; 2: stop */
static cy_stc_autanalog_stt_ac_t stl_opamp_test_ac_stt[] =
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
        .condition = CY_AUTANALOG_STT_AC_CONDITION_SAR_EOS,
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


/* ---- CTB0 / CTB1 (all four opamps, identical: DAC1 -> buffer) ---- */
#define STL_OPAMP_TEST_CTB_STA_CFG \
{ \
    .pwrOpamp0 = CY_AUTANALOG_CTB_OA_PWR_MEDIUM_RAIL, \
    .pwrOpamp1 = CY_AUTANALOG_CTB_OA_PWR_MEDIUM_RAIL, \
    .topologyOpamp0 = CY_AUTANALOG_CTB_OA_TOPO_BUFFER, \
    .topologyOpamp1 = CY_AUTANALOG_CTB_OA_TOPO_BUFFER, \
    .intComp0 = CY_AUTANALOG_CTB_COMP_INT_EDGE_DISABLED, \
    .intComp1 = CY_AUTANALOG_CTB_COMP_INT_EDGE_DISABLED, \
    .capCcOpamp0 = CY_AUTANALOG_CTB_OA_CC_CAP_4_1_pF, \
    .capCcOpamp1 = CY_AUTANALOG_CTB_OA_CC_CAP_4_1_pF, \
    .capFbOpamp0 = CY_AUTANALOG_CTB_OA_FB_CAP_0_pF, \
    .capFbOpamp1 = CY_AUTANALOG_CTB_OA_FB_CAP_0_pF, \
}

#define STL_OPAMP_TEST_CTB_DYN_CFG \
{ \
    .ninvInpPin = CY_AUTANALOG_CTB_OA_NINV_PIN_DISCONNECT, \
    .ninvInpRef = CY_AUTANALOG_CTB_OA_NINV_REF_DAC1, \
    .invInpPin = CY_AUTANALOG_CTB_OA_INV_PIN_DISCONNECT, \
    .resInpPin = CY_AUTANALOG_CTB_OA_RES_PIN_DISCONNECT, \
    .resInpRef = CY_AUTANALOG_CTB_OA_RES_REF_DISCONNECT, \
    .sharedMuxIn = CY_AUTANALOG_CTB_OA_MUX_IN_DISCONNECT, \
    .sharedMuxOut = CY_AUTANALOG_CTB_OA_MUX_OUT_DISCONNECT, \
    .outToPin = false, \
}

#define STL_OPAMP_TEST_CTB_STT_ON \
{ \
    .unlock = true, \
    .enableOpamp0 = true, \
    .cfgOpamp0 = 0U, \
    .gainOpamp0 = CY_AUTANALOG_STT_CTB_OA_GAIN_1_00, \
    .enableOpamp1 = true, \
    .cfgOpamp1 = 1U, \
    .gainOpamp1 = CY_AUTANALOG_STT_CTB_OA_GAIN_1_00, \
}

#define STL_OPAMP_TEST_CTB_STT_HOLD \
{ \
    .unlock = false, \
    .enableOpamp0 = false, \
    .cfgOpamp0 = 0U, \
    .gainOpamp0 = CY_AUTANALOG_STT_CTB_OA_GAIN_1_00, \
    .enableOpamp1 = false, \
    .cfgOpamp1 = 0U, \
    .gainOpamp1 = CY_AUTANALOG_STT_CTB_OA_GAIN_1_00, \
}

static cy_stc_autanalog_ctb_sta_t stl_opamp_test_ctb_0_sta_cfg = STL_OPAMP_TEST_CTB_STA_CFG;
static cy_stc_autanalog_ctb_dyn_t stl_opamp_test_ctb_0_dyn_cfg[] =
{
    STL_OPAMP_TEST_CTB_DYN_CFG,
    STL_OPAMP_TEST_CTB_DYN_CFG,
};
static cy_stc_autanalog_ctb_t stl_opamp_test_ctb_0_cfg =
{
    .ctbStaCfg    = &stl_opamp_test_ctb_0_sta_cfg,
    .ctbDynCfgNum = 2U,
    .ctbDynCfgArr = stl_opamp_test_ctb_0_dyn_cfg,
};
static cy_stc_autanalog_stt_ctb_t stl_opamp_test_ctb_0_stt[] =
{
    STL_OPAMP_TEST_CTB_STT_ON,
    STL_OPAMP_TEST_CTB_STT_ON,
    STL_OPAMP_TEST_CTB_STT_HOLD,
};

static cy_stc_autanalog_ctb_sta_t stl_opamp_test_ctb_1_sta_cfg = STL_OPAMP_TEST_CTB_STA_CFG;
static cy_stc_autanalog_ctb_dyn_t stl_opamp_test_ctb_1_dyn_cfg[] =
{
    STL_OPAMP_TEST_CTB_DYN_CFG,
    STL_OPAMP_TEST_CTB_DYN_CFG,
};
static cy_stc_autanalog_ctb_t stl_opamp_test_ctb_1_cfg =
{
    .ctbStaCfg    = &stl_opamp_test_ctb_1_sta_cfg,
    .ctbDynCfgNum = 2U,
    .ctbDynCfgArr = stl_opamp_test_ctb_1_dyn_cfg,
};
static cy_stc_autanalog_stt_ctb_t stl_opamp_test_ctb_1_stt[] =
{
    STL_OPAMP_TEST_CTB_STT_ON,
    STL_OPAMP_TEST_CTB_STT_ON,
    STL_OPAMP_TEST_CTB_STT_HOLD,
};


/* ---- PRB reference used by the PGA test ---- */
static cy_stc_autanalog_prb_cfg_t stl_opamp_pga_test_prb_ch0_cfg =
{
    .enable = true,
    .src    = CY_AUTANALOG_PRB_VBGR,
    .tap    = CY_AUTANALOG_PRB_TAP_5,
};

static cy_stc_autanalog_prb_t stl_opamp_pga_test_prb_cfg =
{
    .prb = { &stl_opamp_pga_test_prb_ch0_cfg, NULL },
};

static cy_stc_autanalog_stt_prb_t stl_opamp_pga_test_prb_stt[] =
{
    {
        .unlock = true,
        .prbVref0Fw = false,
        .prbVref0Tap = CY_AUTANALOG_PRB_TAP_5,
        .prbVref1Fw = false,
        .prbVref1Tap = CY_AUTANALOG_PRB_TAP_0,
    },
    {
        .unlock = true,
        .prbVref0Fw = false,
        .prbVref0Tap = CY_AUTANALOG_PRB_TAP_5,
        .prbVref1Fw = false,
        .prbVref1Tap = CY_AUTANALOG_PRB_TAP_0,
    },
    {
        .unlock = false,
        .prbVref0Fw = false,
        .prbVref0Tap = CY_AUTANALOG_PRB_TAP_0,
        .prbVref1Fw = false,
        .prbVref1Tap = CY_AUTANALOG_PRB_TAP_0,
    },
};


/* ---- CTB0 / CTB1 (PGA configuration used only by the PGA test) ---- */
#define STL_OPAMP_PGA_TEST_CTB_STA_CFG(cc0, cc1) \
{ \
    .pwrOpamp0 = CY_AUTANALOG_CTB_OA_PWR_MEDIUM_RAIL, \
    .pwrOpamp1 = CY_AUTANALOG_CTB_OA_PWR_MEDIUM_RAIL, \
    .topologyOpamp0 = CY_AUTANALOG_CTB_OA_TOPO_PGA, \
    .topologyOpamp1 = CY_AUTANALOG_CTB_OA_TOPO_PGA, \
    .intComp0 = CY_AUTANALOG_CTB_COMP_INT_EDGE_DISABLED, \
    .intComp1 = CY_AUTANALOG_CTB_COMP_INT_EDGE_DISABLED, \
    .capCcOpamp0 = (cc0), \
    .capCcOpamp1 = (cc1), \
    .capFbOpamp0 = CY_AUTANALOG_CTB_OA_FB_CAP_0_7_pF, \
    .capFbOpamp1 = CY_AUTANALOG_CTB_OA_FB_CAP_0_7_pF, \
}

#define STL_OPAMP_PGA_TEST_CTB_DYN_CFG \
{ \
    .ninvInpPin = CY_AUTANALOG_CTB_OA_NINV_PIN_DISCONNECT, \
    .ninvInpRef = CY_AUTANALOG_CTB_OA_NINV_REF_PRB_OUT0, \
    .invInpPin = CY_AUTANALOG_CTB_OA_INV_PIN_DISCONNECT, \
    .resInpPin = CY_AUTANALOG_CTB_OA_RES_PIN_DISCONNECT, \
    .resInpRef = CY_AUTANALOG_CTB_OA_RES_REF_VSSA, \
    .sharedMuxIn = CY_AUTANALOG_CTB_OA_MUX_IN_DISCONNECT, \
    .sharedMuxOut = CY_AUTANALOG_CTB_OA_MUX_OUT_DISCONNECT, \
    .outToPin = false, \
}

#define STL_OPAMP_PGA_TEST_CTB_STT_ON \
{ \
    .unlock = true, \
    .enableOpamp0 = true, \
    .cfgOpamp0 = 0U, \
    .gainOpamp0 = CY_AUTANALOG_STT_CTB_OA_GAIN_4_00, \
    .enableOpamp1 = true, \
    .cfgOpamp1 = 1U, \
    .gainOpamp1 = CY_AUTANALOG_STT_CTB_OA_GAIN_4_00, \
}

#define STL_OPAMP_PGA_TEST_CTB_ON_STT_ROW_COUNT (2U)

static cy_stc_autanalog_ctb_sta_t stl_opamp_pga_test_ctb_0_sta_cfg =
    STL_OPAMP_PGA_TEST_CTB_STA_CFG(CY_AUTANALOG_CTB_OA_CC_CAP_5_1_pF,
                                   CY_AUTANALOG_CTB_OA_CC_CAP_5_1_pF);
static cy_stc_autanalog_ctb_dyn_t stl_opamp_pga_test_ctb_0_dyn_cfg[] =
{
    STL_OPAMP_PGA_TEST_CTB_DYN_CFG,
    STL_OPAMP_PGA_TEST_CTB_DYN_CFG,
};
static cy_stc_autanalog_ctb_t stl_opamp_pga_test_ctb_0_cfg =
{
    .ctbStaCfg    = &stl_opamp_pga_test_ctb_0_sta_cfg,
    .ctbDynCfgNum = 2U,
    .ctbDynCfgArr = stl_opamp_pga_test_ctb_0_dyn_cfg,
};
static cy_stc_autanalog_stt_ctb_t stl_opamp_pga_test_ctb_0_stt[] =
{
    STL_OPAMP_PGA_TEST_CTB_STT_ON,
    STL_OPAMP_PGA_TEST_CTB_STT_ON,
    STL_OPAMP_TEST_CTB_STT_HOLD,
};

static cy_stc_autanalog_ctb_sta_t stl_opamp_pga_test_ctb_1_sta_cfg =
    STL_OPAMP_PGA_TEST_CTB_STA_CFG(CY_AUTANALOG_CTB_OA_CC_CAP_5_1_pF,
                                   CY_AUTANALOG_CTB_OA_CC_CAP_5_1_pF);
static cy_stc_autanalog_ctb_dyn_t stl_opamp_pga_test_ctb_1_dyn_cfg[] =
{
    STL_OPAMP_PGA_TEST_CTB_DYN_CFG,
    STL_OPAMP_PGA_TEST_CTB_DYN_CFG,
};
static cy_stc_autanalog_ctb_t stl_opamp_pga_test_ctb_1_cfg =
{
    .ctbStaCfg    = &stl_opamp_pga_test_ctb_1_sta_cfg,
    .ctbDynCfgNum = 2U,
    .ctbDynCfgArr = stl_opamp_pga_test_ctb_1_dyn_cfg,
};
static cy_stc_autanalog_stt_ctb_t stl_opamp_pga_test_ctb_1_stt[] =
{
    STL_OPAMP_PGA_TEST_CTB_STT_ON,
    STL_OPAMP_PGA_TEST_CTB_STT_ON,
    STL_OPAMP_TEST_CTB_STT_HOLD,
};


/* ---- SAR ADC: MUX channel n measures opamp n output ---- */
#define STL_OPAMP_TEST_ADC_MUX_CH(pos, neg) \
{ \
    .posPin = (pos), \
    .sign = false, \
    .posCoeff = CY_AUTANALOG_SAR_CH_COEFF_DISABLED, \
    .negPin = (neg), \
    .buffBypass = true, \
    .accShift = false, \
    .negCoeff = CY_AUTANALOG_SAR_CH_COEFF_DISABLED, \
    .muxLimit = CY_AUTANALOG_SAR_LIMIT_STATUS_DISABLED, \
    .fifoSel = CY_AUTANALOG_FIFO_DISABLED, \
}

static cy_stc_autanalog_sar_mux_chan_t stl_opamp_test_adc_mux_ch_cfg[SELFTEST_AUTANALOG_OPAMP_NUM] =
{
    STL_OPAMP_TEST_ADC_MUX_CH(CY_AUTANALOG_SAR_PIN_MUX_CTB0_OA0_OUT,
                              CY_AUTANALOG_SAR_PIN_MUX_CTB0_PIN1),
    STL_OPAMP_TEST_ADC_MUX_CH(CY_AUTANALOG_SAR_PIN_MUX_CTB0_OA1_OUT,
                              CY_AUTANALOG_SAR_PIN_MUX_CTB0_PIN1),
    STL_OPAMP_TEST_ADC_MUX_CH(CY_AUTANALOG_SAR_PIN_MUX_CTB1_OA0_OUT,
                              CY_AUTANALOG_SAR_PIN_MUX_CTB0_PIN1),
    STL_OPAMP_TEST_ADC_MUX_CH(CY_AUTANALOG_SAR_PIN_MUX_CTB1_OA1_OUT,
                              CY_AUTANALOG_SAR_PIN_MUX_CTB0_PIN1),
};

static cy_stc_autanalog_sar_sta_lp_t stl_opamp_test_adc_sta_lp_cfg =
{
    .lpDiffEn     = false,
    /* Buffer is ratiometric with the DAC; the PGA uses PRB VBGR, so its SAR result varies with VDDA. */
    .lpVref       = CY_AUTANALOG_SAR_VREF_VDDA_BY_2,
    .lpSampleTime =
    {
        29U,
        5U,
        5U,
        5U,
    },
};

static cy_stc_autanalog_sar_sta_t stl_opamp_test_adc_sta_cfg =
{
    .lpStaCfg      = &stl_opamp_test_adc_sta_lp_cfg,
    .hsStaCfg      = NULL,
    .posBufPwr     = CY_AUTANALOG_SAR_BUF_PWR_OFF,
    .negBufPwr     = CY_AUTANALOG_SAR_BUF_PWR_OFF,
    .accMode       = CY_AUTANALOG_SAR_ACC_DISABLED,
    .startupCal    = CY_AUTANALOG_SAR_CAL_BOTH,
    .chanID        = false,
    .shiftMode     = false,
    .intMuxChan    =
    {
        &stl_opamp_test_adc_mux_ch_cfg[0U],
        &stl_opamp_test_adc_mux_ch_cfg[1U],
        &stl_opamp_test_adc_mux_ch_cfg[2U],
        &stl_opamp_test_adc_mux_ch_cfg[3U],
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
    .muxResultMask = (uint16_t)(CY_AUTANALOG_SAR_CHAN_MASK_MUX0 |
                                CY_AUTANALOG_SAR_CHAN_MASK_MUX1 |
                                CY_AUTANALOG_SAR_CHAN_MASK_MUX2 |
                                CY_AUTANALOG_SAR_CHAN_MASK_MUX3),
    .firResultMask = (uint8_t)CY_AUTANALOG_SAR_MASK_FIR_DISABLED,
};

/* mux0Sel is the only field the test changes at run time (opamp index) */
static cy_stc_autanalog_sar_seq_tab_lp_t stl_opamp_test_adc_seq_lp_cfg[] =
{
    {
        .chanEn = true,
        .mux0Sel = (uint8_t)CY_AUTANALOG_SAR_CHAN_CFG_MUX0,
        .sampleTimeEn = true,
        .sampleTime = CY_AUTANALOG_SAR_SAMPLE_TIME0,
        .accEn = false,
        .accCount = CY_AUTANALOG_SAR_ACC_CNT2,
        .calReq = CY_AUTANALOG_SAR_CAL_DISABLED,
        .nextAction = CY_AUTANALOG_SAR_NEXT_ACTION_GO_TO_ENTRY_ADDR,
    },
};

static cy_stc_autanalog_sar_t stl_opamp_test_adc_cfg =
{
    .sarStaCfg   = &stl_opamp_test_adc_sta_cfg,
    .hsSeqTabNum = 0U,
    .hsSeqTabArr = NULL,
    .lpSeqTabNum = sizeof(stl_opamp_test_adc_seq_lp_cfg) / sizeof(stl_opamp_test_adc_seq_lp_cfg[0U]),
    .lpSeqTabArr = &stl_opamp_test_adc_seq_lp_cfg[0U],
    .firNum      = 0U,
    .firCfg      = NULL,
    .fifoCfg     = NULL,
};

static cy_stc_autanalog_stt_sar_t stl_opamp_test_adc_stt[] =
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


/* ---- DAC1: constant stimulus, LUT and drive mode are loaded with the config ---- */
static int16_t stl_opamp_test_dac_lut[] =
{
    0,
};

static cy_en_autanalog_dac_out_drive_mode_t stl_opamp_test_dac_drive_mode =
    CY_AUTANALOG_DAC_OUT_DRIVE_MODE_EN;

static cy_stc_autanalog_dac_waveform_t stl_opamp_test_dac_waveform =
{
    .numSamples       = sizeof(stl_opamp_test_dac_lut) / sizeof(stl_opamp_test_dac_lut[0U]),
    .waveformData     = stl_opamp_test_dac_lut,
    .isDriveModeArray = false,
    .driveMode        = &stl_opamp_test_dac_drive_mode,
};

static cy_stc_autanalog_dac_ch_t stl_opamp_test_dac_ch_cfg[] =
{
    {
        .startAddr = 0U,
        .endAddr = 0U,
        .operMode = CY_AUTANALOG_DAC_LUT_OS_ONE_QUAD,
        .sampleAndHold = false,
        .stepSel = CY_AUTANALOG_DAC_STEP_SEL_DISABLED,
        .statSel = CY_AUTANALOG_DAC_STATUS_SEL_DISABLED,
    },
};

static cy_stc_autanalog_dac_sta_t stl_opamp_test_dac_sta_cfg =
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
    .chCfg        = {[0U] = &stl_opamp_test_dac_ch_cfg[0U] },
    .chLimitCfg   = { NULL, NULL,  NULL },
};

static cy_stc_autanalog_dac_t stl_opamp_test_dac_cfg =
{
    .dacStaCfg = &stl_opamp_test_dac_sta_cfg,
    .waveform  = &stl_opamp_test_dac_waveform,
};

static cy_stc_autanalog_stt_dac_t stl_opamp_test_dac_stt[] =
{
    {
        .unlock = true,
        .enable = true,
        .trigger = true,
        .channel = (uint8_t)CY_AUTANALOG_DAC_CHAN_CFG0,
        .direction = CY_AUTANALOG_DAC_DIRECTION_DISABLED,
    },
    {
        .unlock = true,
        .enable = true,
        .trigger = true,
        .channel = (uint8_t)CY_AUTANALOG_DAC_CHAN_CFG0,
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
static cy_stc_autanalog_cfg_t stl_opamp_test_cfg =
{
    .prb    = NULL,
    .ac     = &stl_opamp_test_ac_cfg,
    .ctb    =
    {
        &stl_opamp_test_ctb_0_cfg,
        &stl_opamp_test_ctb_1_cfg,
    },
    .ptcomp =
    {
        NULL,
    },
    .dac    =
    {
        NULL,
        &stl_opamp_test_dac_cfg,
    },
    .sar    =
    {
        &stl_opamp_test_adc_cfg,
    },
};

#define STL_OPAMP_TEST_STT_ROW(i) \
{ \
    .ac = &stl_opamp_test_ac_stt[(i)], \
    .prb = NULL, \
    .ctb = { &stl_opamp_test_ctb_0_stt[(i)], &stl_opamp_test_ctb_1_stt[(i)] }, \
    .ptcomp = { NULL }, \
    .dac = { NULL, &stl_opamp_test_dac_stt[(i)] }, \
    .sar = { &stl_opamp_test_adc_stt[(i)] }, \
}

static cy_stc_autanalog_stt_t stl_opamp_test_stt[] =
{
    STL_OPAMP_TEST_STT_ROW(0U),
    STL_OPAMP_TEST_STT_ROW(1U),
    STL_OPAMP_TEST_STT_ROW(2U),
};

static cy_stc_autanalog_t stl_opamp_test_init =
{
    .configuration        = &stl_opamp_test_cfg,
    .numSttEntries        = sizeof(stl_opamp_test_stt) / sizeof(stl_opamp_test_stt[0U]),
    .stateTransitionTable = &stl_opamp_test_stt[0U],
};

#define STL_OPAMP_PGA_TEST_STT_ROW(i) \
{ \
    .ac = &stl_opamp_test_ac_stt[(i)], \
    .prb = &stl_opamp_pga_test_prb_stt[(i)], \
    .ctb = { &stl_opamp_pga_test_ctb_0_stt[(i)], \
        &stl_opamp_pga_test_ctb_1_stt[(i)] }, \
    .ptcomp = { NULL }, \
    .dac = { NULL, NULL }, \
    .sar = { &stl_opamp_test_adc_stt[(i)] }, \
}

static cy_stc_autanalog_stt_t stl_opamp_pga_test_stt[] =
{
    STL_OPAMP_PGA_TEST_STT_ROW(0U),
    STL_OPAMP_PGA_TEST_STT_ROW(1U),
    STL_OPAMP_PGA_TEST_STT_ROW(2U),
};

static cy_stc_autanalog_cfg_t stl_opamp_pga_test_cfg =
{
    .prb    = &stl_opamp_pga_test_prb_cfg,
    .ac     = &stl_opamp_test_ac_cfg,
    .ctb    =
    {
        &stl_opamp_pga_test_ctb_0_cfg,
        &stl_opamp_pga_test_ctb_1_cfg,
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
        &stl_opamp_test_adc_cfg,
    },
};

static cy_stc_autanalog_t stl_opamp_pga_test_init =
{
    .configuration        = &stl_opamp_pga_test_cfg,
    .numSttEntries        =
        sizeof(stl_opamp_pga_test_stt) / sizeof(stl_opamp_pga_test_stt[0U]),
    .stateTransitionTable = &stl_opamp_pga_test_stt[0U],
};

#endif /* defined(CLASSB_SELF_TEST_OPAMP) && defined(CY_IP_MXS22LPPASS) */

#endif /* SELFTEST_ANALOG_OPAMP_CFG_H */

/* [] END OF FILE */
