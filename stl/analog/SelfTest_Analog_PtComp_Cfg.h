/*******************************************************************************
* File Name: SelfTest_Analog_PtComp_Cfg.h
*
* Description:
*  Autonomous Analog configuration used by SelfTests_PTComparator() on devices with
*  the LPPASS block. The objects are private to the test, so include this
*  header ONLY from SelfTest_Analog.c.
*
*  Test topology: PRB output 0 -> PTComp non-inverting input,
*  PRB output 1 -> PTComp inverting input, the same for COMP0 and COMP1. The
*  comparator under test is selected at run time. The PRB taps in the State
*  Transition Table decide whether its output is high or low.
*
*  State Transition Table:
*    0: wait for the enabled blocks to be ready (PRB and the selected comparator unlocked)
*    1: wait for the comparator settling interval
*    2: stop; PRB and PTComp keep their last settings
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
#if !defined(SELFTEST_ANALOG_PTCOMP_CFG_H)
#define SELFTEST_ANALOG_PTCOMP_CFG_H

#include "SelfTest_Analog.h"

#if defined(CLASSB_SELF_TEST_PTCOMP) && defined(CY_IP_MXS22LPPASS)

#define STL_PTCOMP_TEST_PTC_IDX         (0U)
#define STL_PTCOMP_TEST_AC_ENTRY_STATE  (0U)
/* Dynamic configuration used by both comparators. The PRB output on the non-inverting
 * input is derived from it, the comparator output is high when that PRB output is above
 * the other one. */
#define STL_PTCOMP_TEST_DYN_IDX         (0U)
/* PRB taps for the non-inverting (high) and inverting (low) input */
#define STL_PTCOMP_TEST_TAP_HIGH        (CY_AUTANALOG_PRB_TAP_3)
#define STL_PTCOMP_TEST_TAP_LOW         (CY_AUTANALOG_PRB_TAP_2)
/* Settling interval in AC clocks minus one: 100 clocks of the 4.096 MHz LPOSC, about 24 uS */
#define STL_PTCOMP_TEST_SETTLE_CNT      (99U)


/* ---- Autonomous Controller ---- */
static cy_en_autanalog_ac_out_trigger_mask_t stl_ptcomp_test_ac_out_trig_mask[] =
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

static cy_stc_autanalog_ac_t stl_ptcomp_test_ac_cfg =
{
    .gpioOutEn  = CY_AUTANALOG_STT_AC_GPIO_OUT_DISABLED,
    .mask       =
    {
        &stl_ptcomp_test_ac_out_trig_mask[0U],
        &stl_ptcomp_test_ac_out_trig_mask[1U],
        &stl_ptcomp_test_ac_out_trig_mask[2U],
        &stl_ptcomp_test_ac_out_trig_mask[3U],
        &stl_ptcomp_test_ac_out_trig_mask[4U],
        &stl_ptcomp_test_ac_out_trig_mask[5U],
        &stl_ptcomp_test_ac_out_trig_mask[6U],
        &stl_ptcomp_test_ac_out_trig_mask[7U],
    },
    .timer      =
    {
        .enable = false,
        .clkSrc = CY_AUTANALOG_TIMER_CLK_LP,
        .period = 0U,
    },
};

static cy_stc_autanalog_stt_ac_t stl_ptcomp_test_ac_stt[] =
{
    {
        .unlock = true,
        .lpMode = true,
        .condition = CY_AUTANALOG_STT_AC_CONDITION_BLOCK_READY,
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
        .condition = CY_AUTANALOG_STT_AC_CONDITION_CNT_DONE,
        .action = CY_AUTANALOG_STT_AC_ACTION_WAIT_FOR,
        .branchState = 0U,
        .trigInt = false,
        .count = STL_PTCOMP_TEST_SETTLE_CNT,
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


/* ---- PRB ---- */
static cy_stc_autanalog_prb_cfg_t stl_ptcomp_test_prb_0 =
{
    .enable = true,
    .src    = CY_AUTANALOG_PRB_VDDA,
    .tap    = STL_PTCOMP_TEST_TAP_HIGH,
};

static cy_stc_autanalog_prb_cfg_t stl_ptcomp_test_prb_1 =
{
    .enable = true,
    .src    = CY_AUTANALOG_PRB_VDDA,
    .tap    = STL_PTCOMP_TEST_TAP_LOW,
};

static cy_stc_autanalog_prb_t stl_ptcomp_test_prb_cfg =
{
    .prb =
    {
        &stl_ptcomp_test_prb_0,
        &stl_ptcomp_test_prb_1,
    },
};

/* The taps of the unlocked states are overwritten at run time to match the expected output */
static cy_stc_autanalog_stt_prb_t stl_ptcomp_test_prb_stt[] =
{
    {
        .unlock = true,
        .prbVref0Fw = false,
        .prbVref0Tap = STL_PTCOMP_TEST_TAP_HIGH,
        .prbVref1Fw = false,
        .prbVref1Tap = STL_PTCOMP_TEST_TAP_LOW,
    },
    {
        .unlock = true,
        .prbVref0Fw = false,
        .prbVref0Tap = STL_PTCOMP_TEST_TAP_HIGH,
        .prbVref1Fw = false,
        .prbVref1Tap = STL_PTCOMP_TEST_TAP_LOW,
    },
    {
        .unlock = false,
        .prbVref0Fw = false,
        .prbVref0Tap = CY_AUTANALOG_PRB_TAP_0,
        .prbVref1Fw = false,
        .prbVref1Tap = CY_AUTANALOG_PRB_TAP_0,
    },
};


/* ---- PTComp: COMP0 and COMP1 compare PRB output 0 with PRB output 1, no interrupt ---- */
/* In the unlocked states the test enables only the selected comparator */
static cy_stc_autanalog_stt_ptcomp_t stl_ptcomp_test_ptc_stt[] =
{
    {
        .unlock = true,
        .enableComp0 = true,
        .dynCfgIdxComp0 = STL_PTCOMP_TEST_DYN_IDX,
        .enableComp1 = false,
        .dynCfgIdxComp1 = STL_PTCOMP_TEST_DYN_IDX,
    },
    {
        .unlock = true,
        .enableComp0 = true,
        .dynCfgIdxComp0 = STL_PTCOMP_TEST_DYN_IDX,
        .enableComp1 = false,
        .dynCfgIdxComp1 = STL_PTCOMP_TEST_DYN_IDX,
    },
    {
        .unlock = false,
        .enableComp0 = false,
        .dynCfgIdxComp0 = 0U,
        .enableComp1 = false,
        .dynCfgIdxComp1 = 0U,
    },
};

static cy_stc_autanalog_ptcomp_comp_sta_t stl_ptcomp_test_ptc_sta_cfg =
{
    .lpDivPtcomp    = 0U,
    .powerModeComp0 = CY_AUTANALOG_PTCOMP_COMP_PWR_ULP,
    .powerModeComp1 = CY_AUTANALOG_PTCOMP_COMP_PWR_ULP,
    .compHystComp0  = CY_AUTANALOG_PTCOMP_COMP_HYST_OFF,
    .compHystComp1  = CY_AUTANALOG_PTCOMP_COMP_HYST_OFF,
    .compEdgeComp0  = CY_AUTANALOG_PTCOMP_COMP_INT_DISABLED,
    .compEdgeComp1  = CY_AUTANALOG_PTCOMP_COMP_INT_DISABLED,
    .compPpCfgNum   = 0U,
    .compPpCfgArr   = NULL,
};

static cy_stc_autanalog_ptcomp_comp_dyn_t stl_ptcomp_test_ptc_dyn_cfg[] =
{
    {
        .ninvInpMux = CY_AUTANALOG_PTCOMP_COMP_PRB_OUT0,
        .invInpMux = CY_AUTANALOG_PTCOMP_COMP_PRB_OUT1,
    },
};

static cy_stc_autanalog_ptcomp_t stl_ptcomp_test_ptc_cfg =
{
    .ptcompStaCfg    = &stl_ptcomp_test_ptc_sta_cfg,
    .ptcompDynCfgNum = sizeof(stl_ptcomp_test_ptc_dyn_cfg) / sizeof(stl_ptcomp_test_ptc_dyn_cfg[0U]),
    .ptcompDynCfgArr = stl_ptcomp_test_ptc_dyn_cfg,
};


/* ---- Top level ---- */
static cy_stc_autanalog_cfg_t stl_ptcomp_test_cfg =
{
    .prb    = &stl_ptcomp_test_prb_cfg,
    .ac     = &stl_ptcomp_test_ac_cfg,
    .ptcomp =
    {
        [STL_PTCOMP_TEST_PTC_IDX] = &stl_ptcomp_test_ptc_cfg,
    },
};

#define STL_PTCOMP_TEST_STT_ROW(i) \
{ \
    .ac = &stl_ptcomp_test_ac_stt[(i)], \
    .prb = &stl_ptcomp_test_prb_stt[(i)], \
    .ptcomp = { [STL_PTCOMP_TEST_PTC_IDX] = &stl_ptcomp_test_ptc_stt[(i)] }, \
}

static cy_stc_autanalog_stt_t stl_ptcomp_test_stt[] =
{
    STL_PTCOMP_TEST_STT_ROW(0U),
    STL_PTCOMP_TEST_STT_ROW(1U),
    STL_PTCOMP_TEST_STT_ROW(2U),
};

static cy_stc_autanalog_t stl_ptcomp_test_init =
{
    .configuration        = &stl_ptcomp_test_cfg,
    .numSttEntries        = sizeof(stl_ptcomp_test_stt) / sizeof(stl_ptcomp_test_stt[0U]),
    .stateTransitionTable = &stl_ptcomp_test_stt[0U],
};

#endif /* defined(CLASSB_SELF_TEST_PTCOMP) && defined(CY_IP_MXS22LPPASS) */

#endif /* SELFTEST_ANALOG_PTCOMP_CFG_H */

/* [] END OF FILE */
