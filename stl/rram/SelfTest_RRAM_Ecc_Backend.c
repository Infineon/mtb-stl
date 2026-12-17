/***************************************************************************//**
 * \file SelfTest_RRAM_Ecc_Backend.c
 * \version 1.0.0
 *
 * Access of the RRAM ECC modules to the RRAM controller hardware: the PC lock,
 * the indirect read and write sequence and the mapping of addresses. See
 * SelfTest_RRAM_Ecc_Backend.h for the RRAM driver functions this file stands in for.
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
 ******************************************************************************/
#include "cy_pdl.h"

#include "SelfTest_RRAM_Ecc.h"
#include "SelfTest_RRAM_Ecc_Backend.h"

#if defined(CY_IP_MXS22RRAMC) && (CY_IP_MXS22RRAMC_VERSION == 1u)

#include "cy_ms_ctl.h"
#if defined(WA__PM_0159902_6)
#include "cy_ipc_drv.h"
#endif

/* The RRAM IP state machine always returns to idle; the limit is a safety measure.
 * 4,000,000 CPU cycles are 10 ms at 400 MHz, the same limit as in the RRAM driver. */
#define STL_RRAM_BACKEND_BUSY_POLL_CYCLES   (50UL)
#define STL_RRAM_BACKEND_BUSY_POLL_LIMIT    (4000000UL / STL_RRAM_BACKEND_BUSY_POLL_CYCLES)

/* Sizes of the supported regions. The end address macros of the driver expand into
 * expressions without full parentheses (MISRA Rule 12.1), so the sizes are used.
 * The size of MAIN is calculated from the raw size of the device, because CY_RRAM_MAIN_N
 * contains the reclaimed band (CY_RRAM_RECLAIM_SIZE) in some versions of the driver and not in others. */
#define STL_RRAM_BACKEND_MAIN_SIZE          ((CPUSS_RRAMC_MAIN_N * CY_RRAM_REGION_SIZE_UNIT * CY_RRAMC_NUM_MACROS_MUL) + \
                                             CY_RRAM_RECLAIM_SIZE)
#define STL_RRAM_BACKEND_OTP_SIZE           (CY_RRAM_GENERAL_OTP_SIZE_INTERNAL)

static uint32_t STL_RRAM_Backend_ActivePc(void)
{
    #if (CY_CPU_CORTEX_M33)
    return Cy_Ms_Ctl_GetActivePC(CY_MS_CTL_ID_CM33_0);
    #elif (CY_CPU_CORTEX_M55)
    return Cy_Ms_Ctl_GetActivePCV1(CY_MS_CTL_ID_CM55_MS_0);
    #else
    #error "The RRAM ECC monitoring supports only Cortex-M33 and Cortex-M55"
    #endif
}


static bool STL_RRAM_Backend_LockTry(RRAMC_Type* base)
{
    bool acquired = false;
    bool busy;
    uint32_t irq = Cy_SysLib_EnterCriticalSection();

    #if defined(WA__PM_0159902_6)
    IPC_STRUCT_Type* ipc = Cy_IPC_Drv_GetIpcBaseAddress(CY_IPC_CHAN_RRAM_LOCK);

    busy = Cy_IPC_Drv_IsLockAcquired(ipc);
    if (!busy)
    {
        busy = (CY_IPC_DRV_SUCCESS != Cy_IPC_Drv_LockAcquire(ipc));
    }
    #else
    busy = (_FLD2VAL(RRAMC_RRAMC_PC_MASK_PC_LOCK, RRAM_PC_MASK(base)) == CY_RRAM_PC_LOCK_ACQUIRE);
    #endif

    if (!busy)
    {
        RRAM_PC_MASK(base) |= _VAL2FLD(RRAMC_RRAMC_PC_MASK_PC_LOCK, CY_RRAM_PC_LOCK_ACQUIRE);

        acquired = (_FLD2VAL(RRAMC_RRAMC_PC_MASK_PC, RRAM_PC_MASK(base)) == STL_RRAM_Backend_ActivePc()) &&
                   (_FLD2VAL(RRAMC_RRAMC_PC_MASK_PC_LOCK, RRAM_PC_MASK(base)) == CY_RRAM_PC_LOCK_ACQUIRE);
        if (!acquired)
        {
            /* The lock may belong to another PC, which must not be released */
            if (_FLD2VAL(RRAMC_RRAMC_PC_MASK_PC, RRAM_PC_MASK(base)) == STL_RRAM_Backend_ActivePc())
            {
                RRAM_PC_MASK(base) &= ~RRAMC_RRAMC_PC_MASK_PC_LOCK_Msk;
            }
            #if defined(WA__PM_0159902_6)
            (void)Cy_IPC_Drv_LockRelease(ipc, CY_IPC_NO_NOTIFICATION);
            #endif
        }
    }

    Cy_SysLib_ExitCriticalSection(irq);
    return acquired;
}


static bool STL_RRAM_Backend_LockAcquire(RRAMC_Type* base)
{
    bool acquired = false;

    uint32_t us = 0U;

    while ((us < STL_RRAM_ECC_LOCK_TIMEOUT_US) && !acquired)
    {
        acquired = STL_RRAM_Backend_LockTry(base);
        if (!acquired)
        {
            Cy_SysLib_DelayUs(1U);
        }
        us++;
    }
    return acquired;
}


static void STL_RRAM_Backend_LockRelease(RRAMC_Type* base)
{
    RRAM_PC_MASK(base) &= ~RRAMC_RRAMC_PC_MASK_PC_LOCK_Msk;
    #if defined(WA__PM_0159902_6)
    (void)Cy_IPC_Drv_LockRelease(Cy_IPC_Drv_GetIpcBaseAddress(CY_IPC_CHAN_RRAM_LOCK), CY_IPC_NO_NOTIFICATION);
    #endif
}


static void STL_RRAM_Backend_SetOperation(RRAMC_Type* base, cy_en_rram_operation_t operation)
{
    uint32_t prog = RRAM_NVM_PROG(base) & ~RRAMC_RRAM_SFR_NVM_PROG_ACTION_Msk;

    RRAM_NVM_PROG(base) = prog | _VAL2FLD(RRAMC_RRAM_SFR_NVM_PROG_ACTION, operation);
}


/* Returns the offset of a block address (non-secure alias) from the start of MAIN. MAIN is reached
 * through the S-AHB alias, and on CM33 also through the C-AHB alias, as the RRAM driver does. */
static bool STL_RRAM_Backend_MainOffset(uint32_t addrNs, uint32_t* offset)
{
    bool found = false;

    if ((addrNs >= CY_RRAM_MAIN_HOST_NS_START_ADDRESS) &&
        ((addrNs - CY_RRAM_MAIN_HOST_NS_START_ADDRESS) <= (STL_RRAM_BACKEND_MAIN_SIZE - CY_RRAM_BLOCK_SIZE_BYTES)))
    {
        *offset = addrNs - CY_RRAM_MAIN_HOST_NS_START_ADDRESS;
        found = true;
    }
    #if (CY_CPU_CORTEX_M33)
    else if ((addrNs >= CY_RRAM_MAIN_HOST_CBUS_NS_START_ADDRESS) &&
             ((addrNs - CY_RRAM_MAIN_HOST_CBUS_NS_START_ADDRESS) <=
              (STL_RRAM_BACKEND_MAIN_SIZE - CY_RRAM_BLOCK_SIZE_BYTES)))
    {
        *offset = addrNs - CY_RRAM_MAIN_HOST_CBUS_NS_START_ADDRESS;
        found = true;
    }
    #endif
    else
    {
        /* Not an address of MAIN */
    }

    return found;
}


/* Maps a block address (non-secure or secure alias) to the physical block address
 * that NVM_ADDR takes, the same way the RRAM driver does. The region is returned
 * if the pointer is not NULL. */
static bool STL_RRAM_Backend_Translate(uint32_t addr, uint32_t* physicalBlock, stl_rram_region_t* region)
{
    uint32_t addrNs = addr & ~CY_RRAM_S_OFFSET_MASK;
    uint32_t mainOffset = 0UL;
    bool valid = false;

    if (((addrNs % CY_RRAM_BLOCK_SIZE_BYTES) == 0UL) && STL_RRAM_Backend_MainOffset(addrNs, &mainOffset))
    {
        *physicalBlock = CY_RRAM_PHYSICAL_MAIN_BASE_ADDR + (mainOffset / CY_RRAM_BLOCK_SIZE_BYTES);
        if (region != NULL)
        {
            *region = STL_RRAM_REGION_MAIN;
        }
        valid = true;
    }
    else if (((addrNs % CY_RRAM_BLOCK_SIZE_BYTES) == 0UL) &&
             (addrNs >= CY_RRAM_GENERAL_OTP_MMIO_NS_START_ADDRESS) &&
             ((addrNs - CY_RRAM_GENERAL_OTP_MMIO_NS_START_ADDRESS) <=
              (STL_RRAM_BACKEND_OTP_SIZE - CY_RRAM_BLOCK_SIZE_BYTES)))
    {
        *physicalBlock = CY_RRAM_PHYSICAL_GENERAL_OTP_BASE_ADDR +
                         ((addrNs - CY_RRAM_GENERAL_OTP_MMIO_NS_START_ADDRESS) / CY_RRAM_BLOCK_SIZE_BYTES);
        if (region != NULL)
        {
            *region = STL_RRAM_REGION_GENERAL_OTP;
        }
        valid = true;
    }
    else
    {
        /* Not a block of a supported region */
    }

    return valid;
}


static bool STL_RRAM_Backend_WaitIdle(RRAMC_Type* base)
{
    uint32_t timeout = STL_RRAM_BACKEND_BUSY_POLL_LIMIT;

    while ((0U != _FLD2VAL(RRAMC_RRAM_SFR_NVM_STATUS_BUSY, RRAM_NVM_STATUS(base))) && (0UL != timeout))
    {
        timeout--;
        Cy_SysLib_DelayCycles(STL_RRAM_BACKEND_BUSY_POLL_CYCLES);
    }

    return (0U == _FLD2VAL(RRAMC_RRAM_SFR_NVM_STATUS_BUSY, RRAM_NVM_STATUS(base)));
}


/* Starts the internal read of a block in the indirect write mode. The lock must be held.
 * Returns true when the read finished. */
static bool STL_RRAM_Backend_StartIndirect(RRAMC_Type* base, uint32_t physicalBlock)
{
    /* Clear the previous flags and drop the read buffer: the flags are not
     * updated for a block that is already in the read buffer. */
    RRAM_NVM_PROG(base) |= RRAMC_RRAM_SFR_NVM_PROG_RSTVERR_Msk | RRAMC_RRAM_SFR_NVM_PROG_RSTECC_Msk |
                           RRAMC_RRAM_SFR_NVM_PROG_RBINVAL_Msk;
    STL_RRAM_Backend_SetOperation(base, CY_RRAM_IDLE);
    STL_RRAM_Backend_SetOperation(base, CY_RRAM_INDIRECT_WRITE);

    /* Writing the address starts the internal read of the block */
    RRAM_NVM_ADDR(base) = physicalBlock;

    return STL_RRAM_Backend_WaitIdle(base);
}


bool STL_RRAM_Backend_GetRegion(uint32_t addr, stl_rram_region_t* region)
{
    uint32_t physicalBlock = 0UL;

    return STL_RRAM_Backend_Translate(addr, &physicalBlock, region);
}


cy_en_rram_status_t STL_RRAM_Backend_GetBlockEccStatus(RRAMC_Type* base, uint32_t addr, uint32_t* eccFlags)
{
    cy_en_rram_status_t status = CY_RRAM_BAD_PARAM;
    uint32_t physicalBlock = 0UL;

    if ((eccFlags != NULL) && STL_RRAM_Backend_Translate(addr, &physicalBlock, NULL))
    {
        if (!STL_RRAM_Backend_LockAcquire(base))
        {
            status = CY_RRAM_ACQUIRE_PC_LOCK_FAIL;
        }
        else
        {
            if (STL_RRAM_Backend_StartIndirect(base, physicalBlock))
            {
                *eccFlags = RRAM_NVM_STATUS(base) & STL_RRAM_ECC_FLAGS;
                status = CY_RRAM_SUCCESS;
            }
            else
            {
                status = CY_RRAM_OPERATION_TIME_OUT_ERROR;
            }

            /* Leave the indirect write mode without starting the write */
            STL_RRAM_Backend_SetOperation(base, CY_RRAM_IDLE);
            STL_RRAM_Backend_LockRelease(base);
        }
    }

    return status;
}


cy_en_rram_status_t STL_RRAM_Backend_OtpOverwriteBlock(RRAMC_Type* base, uint32_t addr, const uint32_t* data)
{
    cy_en_rram_status_t status = CY_RRAM_BAD_PARAM;
    uint32_t physicalBlock = 0UL;

    if ((data != NULL) && STL_RRAM_Backend_Translate(addr, &physicalBlock, NULL))
    {
        if (!STL_RRAM_Backend_LockAcquire(base))
        {
            status = CY_RRAM_ACQUIRE_PC_LOCK_FAIL;
        }
        else
        {
            volatile uint32_t* block = (volatile uint32_t*)addr;

            if (!STL_RRAM_Backend_StartIndirect(base, physicalBlock))
            {
                status = CY_RRAM_OPERATION_TIME_OUT_ERROR;
            }
            else
            {
                for (uint32_t word = 0UL; word < CY_RRAM_BLOCK_SIZE_WORDS; word++)
                {
                    block[word] = data[word];
                }
                #if defined(__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1U)
                /* Like the RRAM driver: the words must reach the RRAM controller before the operation starts */
                SCB_CleanDCache_by_Addr((uint32_t*)addr, (int32_t)CY_RRAM_BLOCK_SIZE_BYTES);
                #endif
                RRAM_NVM_PROG(base) |= RRAMC_RRAM_SFR_NVM_PROG_STARTOP_Msk;

                if (!STL_RRAM_Backend_WaitIdle(base))
                {
                    status = CY_RRAM_OPERATION_TIME_OUT_ERROR;
                }
                else
                {
                    /* NVM_HRESP is not checked: it logs AHB errors, and the result of an indirect
                     * write is not reported there. The caller has to read the block back. */
                    status = CY_RRAM_SUCCESS;
                }
            }

            STL_RRAM_Backend_SetOperation(base, CY_RRAM_IDLE);
            STL_RRAM_Backend_LockRelease(base);
        }
    }

    return status;
}


#endif /* defined(CY_IP_MXS22RRAMC) && (CY_IP_MXS22RRAMC_VERSION == 1u) */
