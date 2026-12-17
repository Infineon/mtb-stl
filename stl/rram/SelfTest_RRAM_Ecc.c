/***************************************************************************//**
 * \file SelfTest_RRAM_Ecc.c
 * \version 1.0.0
 *
 * RRAM ECC monitoring and the RRAM ECC injection test. The access to the RRAM
 * controller hardware is in SelfTest_RRAM_Ecc_Backend.c.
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

/* Pause between two attempts to take the RRAM lock */
#define STL_RRAM_ECC_RETRY_PAUSE_US     (1U)

/* The value of the position in the state that starts a new pass; no block has this address */
#define STL_RRAM_ECC_NEW_PASS           (0UL)

static bool STL_RRAM_ECC_HasFaults(const stl_rram_ecc_state_t* state)
{
    return ((state->uncorrectableBlocks != 0UL) || (state->addressMismatchBlocks != 0UL));
}


/* Adds one block to the state. Returns true if the block is faulty. */
static bool STL_RRAM_ECC_Record(stl_rram_ecc_state_t* state, uint32_t eccFlags, uint32_t addr)
{
    const bool failedBefore = STL_RRAM_ECC_HasFaults(state);
    bool faulty = false;

    if (0U != (eccFlags & STL_RRAM_ECCA_FLAG))
    {
        state->addressMismatchBlocks++;
        faulty = true;
    }

    if (0U != (eccFlags & STL_RRAM_ECC4_FLAG))
    {
        state->uncorrectableBlocks++;
        faulty = true;
    }
    else if (0U != (eccFlags & STL_RRAM_ECC3_FLAG))
    {
        state->corrected3Bit++;
    }
    else if (0U != (eccFlags & STL_RRAM_ECC2_FLAG))
    {
        state->corrected2Bit++;
    }
    else if (0U != (eccFlags & STL_RRAM_ECC1_FLAG))
    {
        state->corrected1Bit++;
    }
    else
    {
        /* No ECC flag: the block is clean */
    }

    if (faulty && !failedBefore)
    {
        state->firstFaultyAddress = addr;
    }

    return faulty;
}


static void STL_RRAM_ECC_StartPass(stl_rram_ecc_state_t* state, uint32_t startAddress)
{
    state->currentAddress = startAddress;
    state->corrected1Bit = 0UL;
    state->corrected2Bit = 0UL;
    state->corrected3Bit = 0UL;
    state->uncorrectableBlocks = 0UL;
    state->addressMismatchBlocks = 0UL;
    state->firstFaultyAddress = 0UL;
}


/* The range is aligned to the blocks and lies in one supported region. Both ends must be
 * blocks of the same region, so that the range does not leave the region or touch another one. */
static bool STL_RRAM_ECC_IsRangeValid(uint32_t startAddress, uint32_t endAddress)
{
    stl_rram_region_t regionFirst = STL_RRAM_REGION_MAIN;
    stl_rram_region_t regionLast = STL_RRAM_REGION_MAIN;
    bool valid = false;

    if ((startAddress < endAddress) &&
        ((startAddress % CY_RRAM_BLOCK_SIZE_BYTES) == 0UL) &&
        ((endAddress % CY_RRAM_BLOCK_SIZE_BYTES) == 0UL))
    {
        valid = STL_RRAM_Backend_GetRegion(startAddress, &regionFirst) &&
                STL_RRAM_Backend_GetRegion(endAddress - CY_RRAM_BLOCK_SIZE_BYTES, &regionLast) &&
                (regionFirst == regionLast);
    }

    return valid;
}


/* The position of a scan is a new pass, or a block boundary in the range (the end included) */
static bool STL_RRAM_ECC_IsPositionValid(uint32_t position, uint32_t startAddress, uint32_t endAddress)
{
    return (position == STL_RRAM_ECC_NEW_PASS) ||
           ((position >= startAddress) && (position <= endAddress) &&
            ((position % CY_RRAM_BLOCK_SIZE_BYTES) == 0UL));
}


/*******************************************************************************
* Function Name: SelfTest_RRAM_Ecc_Scan
*******************************************************************************/
uint8_t SelfTest_RRAM_Ecc_Scan(uint32_t startAddress, uint32_t endAddress, stl_rram_ecc_state_t* state,
                               uint32_t rramBlocksToTest)
{
    uint8_t status = PASS_STILL_TESTING_STATUS;
    uint32_t blocks = rramBlocksToTest;

    if ((state == NULL) || (blocks == 0UL) || !STL_RRAM_ECC_IsRangeValid(startAddress, endAddress) ||
        !STL_RRAM_ECC_IsPositionValid(state->currentAddress, startAddress, endAddress))
    {
        return ERROR_BAD_PARAM;
    }

    /* The first call, or a call after the last block of a pass, starts a new pass */
    if ((state->currentAddress == STL_RRAM_ECC_NEW_PASS) || (state->currentAddress == endAddress))
    {
        STL_RRAM_ECC_StartPass(state, startAddress);
    }

    uint32_t blocksLeft = (endAddress - state->currentAddress) / CY_RRAM_BLOCK_SIZE_BYTES;
    if (blocks > blocksLeft)
    {
        blocks = blocksLeft;
    }

    uint32_t i = 0UL;

    while ((i < blocks) && (status == PASS_STILL_TESTING_STATUS))
    {
        uint32_t eccFlags = 0UL;
        cy_en_rram_status_t rramStatus = STL_RRAM_Backend_GetBlockEccStatus(STL_RRAM_ECC_RRAMC,
                                                                            state->currentAddress, &eccFlags);

        if (rramStatus == CY_RRAM_SUCCESS)
        {
            if (STL_RRAM_ECC_Record(state, eccFlags, state->currentAddress))
            {
                status = ERROR_STATUS;
            }
            state->currentAddress += CY_RRAM_BLOCK_SIZE_BYTES;
        }
        else if ((rramStatus == CY_RRAM_ACQUIRE_PC_LOCK_FAIL) || (rramStatus == CY_RRAM_OPERATION_TIME_OUT_ERROR))
        {
            /* Not an ECC failure; the same block is read again by the next call */
            status = MTB_STL_ERROR_TIMEOUT;
        }
        else
        {
            status = ERROR_BAD_PARAM;
        }
        i++;
    }

    if ((status == PASS_STILL_TESTING_STATUS) && (state->currentAddress == endAddress))
    {
        status = STL_RRAM_ECC_HasFaults(state) ? ERROR_STATUS : PASS_COMPLETE_STATUS;
    }

    return status;
}


/*******************************************************************************
* ECC injection test on prepared General OTP blocks
*******************************************************************************/

#define STL_RRAM_INJ_BLOCKS             (4UL)
#define STL_RRAM_INJ_MARKER_BLOCKS      (1UL)
#define STL_RRAM_INJ_REGION_BYTES       ((STL_RRAM_INJ_MARKER_BLOCKS + STL_RRAM_INJ_BLOCKS) * CY_RRAM_BLOCK_SIZE_BYTES)

/* The index of the block with 4 wrong bits, which is uncorrectable */
#define STL_RRAM_INJ_UNCORRECTABLE_IDX  (STL_RRAM_INJ_BLOCKS - 1UL)

/* The pattern with the wrong bits is in the last word of a block */
#define STL_RRAM_INJ_PATTERN_WORD       (CY_RRAM_BLOCK_SIZE_WORDS - 1UL)

/* Content of a read buffer before a read; a read that fails leaves it unchanged */
#define STL_RRAM_INJ_READ_FILL          (0xDEADBEEFUL)

/* ECC flags that mean data which the ECC could not correct */
#define STL_RRAM_INJ_UNCORRECTABLE_FLAGS    (STL_RRAM_ECC4_FLAG | STL_RRAM_ECCA_FLAG)

/* The first block of the region is the marker. It is written last, after the
 * four error blocks passed their check, and is read like normal OTP data. The
 * signature is a fixed value that does not occur in other OTP data. */
static const uint32_t stlRramEcc_marker[CY_RRAM_BLOCK_SIZE_WORDS] =
{
    0x52544C53UL, 0x43434553UL, 0xA55A3CC3UL, 0x5AA5C33CUL
};

typedef enum
{
    STL_RRAM_INJ_CLEAN,     /* all zero, no ECC flag: not prepared */
    STL_RRAM_INJ_PATTERN,   /* the pattern only: preparation was interrupted */
    STL_RRAM_INJ_PREPARED,  /* expected flag and expected read result */
    STL_RRAM_INJ_FAULT,     /* ECC flags or read result differ from the expected ones */
    STL_RRAM_INJ_UNKNOWN    /* foreign content without ECC flags */
} stl_rram_inj_state_t;

static void STL_RRAM_ECC_BlockFill(uint32_t* block, uint32_t value)
{
    for (uint32_t word = 0UL; word < CY_RRAM_BLOCK_SIZE_WORDS; word++)
    {
        block[word] = value;
    }
}


static bool STL_RRAM_ECC_BlockIsZero(const uint32_t* block)
{
    uint32_t bits = 0UL;

    for (uint32_t word = 0UL; word < CY_RRAM_BLOCK_SIZE_WORDS; word++)
    {
        bits |= block[word];
    }
    return (bits == 0UL);
}


static bool STL_RRAM_ECC_BlockEquals(const uint32_t* first, const uint32_t* second)
{
    bool equal = true;

    for (uint32_t word = 0UL; word < CY_RRAM_BLOCK_SIZE_WORDS; word++)
    {
        equal = equal && (first[word] == second[word]);
    }
    return equal;
}


/* The error block blockIdx (0 to 3) holds blockIdx + 1 wrong bits: the pattern with
 * that number of set bits is written to the last word of an otherwise zero block */
static void STL_RRAM_ECC_InjFillPattern(uint32_t* block, uint32_t blockIdx)
{
    STL_RRAM_ECC_BlockFill(block, 0UL);
    block[STL_RRAM_INJ_PATTERN_WORD] = (1UL << (blockIdx + 1UL)) - 1UL;
}


static uint32_t STL_RRAM_ECC_InjGetFlag(uint32_t blockIdx)
{
    static const uint32_t flags[STL_RRAM_INJ_BLOCKS] =
    {
        STL_RRAM_ECC1_FLAG, STL_RRAM_ECC2_FLAG, STL_RRAM_ECC3_FLAG, STL_RRAM_ECC4_FLAG
    };

    return flags[blockIdx];
}


/* The error blocks follow the marker block at the start of the region */
static uint32_t STL_RRAM_ECC_InjGetBlockAddr(uint32_t regionAddr, uint32_t blockIdx)
{
    return regionAddr + ((blockIdx + STL_RRAM_INJ_MARKER_BLOCKS) * CY_RRAM_BLOCK_SIZE_BYTES);
}


/* The driver functions do not wait for the lock; repeat them like the monitoring does */
static cy_en_rram_status_t STL_RRAM_ECC_TsReadBlock(RRAMC_Type* base, uint32_t addr, uint32_t* data)
{
    cy_en_rram_status_t status = CY_RRAM_ACQUIRE_PC_LOCK_FAIL;
    uint32_t us = 0U;

    while ((us < STL_RRAM_ECC_LOCK_TIMEOUT_US) && (status == CY_RRAM_ACQUIRE_PC_LOCK_FAIL))
    {
        status = Cy_RRAM_TSReadByteArray(base, addr, (uint8_t*)data, CY_RRAM_BLOCK_SIZE_BYTES);
        if (status == CY_RRAM_ACQUIRE_PC_LOCK_FAIL)
        {
            Cy_SysLib_DelayUs(STL_RRAM_ECC_RETRY_PAUSE_US);
        }
        us++;
    }
    return status;
}


static cy_en_rram_status_t STL_RRAM_ECC_OtpWriteData(RRAMC_Type* base, uint32_t addr, const uint32_t* data)
{
    cy_en_rram_status_t status = CY_RRAM_ACQUIRE_PC_LOCK_FAIL;
    uint32_t us = 0U;

    while ((us < STL_RRAM_ECC_LOCK_TIMEOUT_US) && (status == CY_RRAM_ACQUIRE_PC_LOCK_FAIL))
    {
        status = Cy_RRAM_OtpWriteBlock(base, addr, (const uint8_t*)data);
        if (status == CY_RRAM_ACQUIRE_PC_LOCK_FAIL)
        {
            Cy_SysLib_DelayUs(STL_RRAM_ECC_RETRY_PAUSE_US);
        }
        us++;
    }
    return status;
}


static cy_en_rram_status_t STL_RRAM_ECC_OtpWritePattern(RRAMC_Type* base, uint32_t addr, uint32_t blockIdx)
{
    uint32_t data[CY_RRAM_BLOCK_SIZE_WORDS];

    STL_RRAM_ECC_InjFillPattern(data, blockIdx);
    return STL_RRAM_ECC_OtpWriteData(base, addr, data);
}


/* The all-zero overwrite of a block that holds a pattern: the ECC then reads the
 * block as a block with a known number of wrong bits */
static cy_en_rram_status_t STL_RRAM_ECC_OtpWriteZero(RRAMC_Type* base, uint32_t addr)
{
    static const uint32_t zeroBlock[CY_RRAM_BLOCK_SIZE_WORDS] = { 0UL, 0UL, 0UL, 0UL };

    return STL_RRAM_Backend_OtpOverwriteBlock(base, addr, zeroBlock);
}


/* Reads the error block blockIdx of the region with the ECC flags and the data, and classifies it */
static cy_en_rram_status_t STL_RRAM_ECC_InjClassify(RRAMC_Type* base, uint32_t addr, uint32_t blockIdx,
                                                    stl_rram_inj_state_t* state)
{
    uint32_t flags = 0UL;
    uint32_t data[CY_RRAM_BLOCK_SIZE_WORDS];
    cy_en_rram_status_t status = STL_RRAM_Backend_GetBlockEccStatus(base, addr, &flags);

    STL_RRAM_ECC_BlockFill(data, STL_RRAM_INJ_READ_FILL);

    if (status == CY_RRAM_SUCCESS)
    {
        status = STL_RRAM_ECC_TsReadBlock(base, addr, data);
    }

    if ((status == CY_RRAM_SUCCESS) || (status == CY_RRAM_ECC_FAIL))
    {
        const bool dataRead = (status == CY_RRAM_SUCCESS);
        const bool zero = dataRead && STL_RRAM_ECC_BlockIsZero(data);
        const uint32_t expectedFlag = STL_RRAM_ECC_InjGetFlag(blockIdx);
        uint32_t expectedPattern[CY_RRAM_BLOCK_SIZE_WORDS];

        STL_RRAM_ECC_InjFillPattern(expectedPattern, blockIdx);
        const bool pattern = dataRead && STL_RRAM_ECC_BlockEquals(data, expectedPattern);

        flags &= STL_RRAM_ECC_FLAGS;

        if (flags == 0UL)
        {
            if (zero)
            {
                *state = STL_RRAM_INJ_CLEAN;
            }
            else if (pattern)
            {
                *state = STL_RRAM_INJ_PATTERN;
            }
            else
            {
                /* Uncorrectable without a flag is a fault; other data is foreign content */
                *state = dataRead ? STL_RRAM_INJ_UNKNOWN : STL_RRAM_INJ_FAULT;
            }
        }
        else if (flags != expectedFlag)
        {
            *state = STL_RRAM_INJ_FAULT;
        }
        else if (blockIdx < STL_RRAM_INJ_UNCORRECTABLE_IDX)
        {
            *state = zero ? STL_RRAM_INJ_PREPARED : STL_RRAM_INJ_FAULT;
        }
        else
        {
            *state = (!dataRead) ? STL_RRAM_INJ_PREPARED : STL_RRAM_INJ_FAULT;
        }
        status = CY_RRAM_SUCCESS;
    }

    return status;
}


/* Lock and time out of the driver or the module are not an ECC failure either */
static uint8_t STL_RRAM_ECC_InjGetStatus(cy_en_rram_status_t status)
{
    return ((status == CY_RRAM_ACQUIRE_PC_LOCK_FAIL) || (status == CY_RRAM_OPERATION_TIME_OUT_ERROR))
           ? MTB_STL_ERROR_TIMEOUT : ERROR_RRAM_OTP_NOT_USABLE;
}


static uint8_t STL_RRAM_ECC_InjClassifyAll(RRAMC_Type* base, uint32_t addr, stl_rram_inj_state_t* state)
{
    uint8_t status = OK_STATUS;
    uint32_t blockIdx = 0UL;

    while ((blockIdx < STL_RRAM_INJ_BLOCKS) && (status == OK_STATUS))
    {
        cy_en_rram_status_t rramStatus =
            STL_RRAM_ECC_InjClassify(base, STL_RRAM_ECC_InjGetBlockAddr(addr, blockIdx), blockIdx, &state[blockIdx]);

        if (rramStatus != CY_RRAM_SUCCESS)
        {
            status = STL_RRAM_ECC_InjGetStatus(rramStatus);
        }
        blockIdx++;
    }
    return status;
}


/* Reads the marker block. OK_STATUS: *present tells whether the signature is there. A bit that
 * the ECC corrected does not matter if the data is the signature: the ECC works.
 * ERROR_STATUS: an uncorrectable error or an address mismatch in a block that is normal OTP data.
 * ERROR_RRAM_OTP_NOT_USABLE: other content, including all zero data with a corrected error,
 * which is a block with an injected error of another region. */
static uint8_t STL_RRAM_ECC_InjReadMarker(RRAMC_Type* base, uint32_t addr, bool* present)
{
    uint32_t flags = 0UL;
    uint32_t data[CY_RRAM_BLOCK_SIZE_WORDS];
    uint8_t status;
    cy_en_rram_status_t rramStatus = STL_RRAM_Backend_GetBlockEccStatus(base, addr, &flags);

    STL_RRAM_ECC_BlockFill(data, STL_RRAM_INJ_READ_FILL);

    if (rramStatus == CY_RRAM_SUCCESS)
    {
        rramStatus = STL_RRAM_ECC_TsReadBlock(base, addr, data);
    }

    if (rramStatus == CY_RRAM_ECC_FAIL)
    {
        status = ERROR_STATUS;
    }
    else if (rramStatus != CY_RRAM_SUCCESS)
    {
        status = STL_RRAM_ECC_InjGetStatus(rramStatus);
    }
    else if ((flags & STL_RRAM_INJ_UNCORRECTABLE_FLAGS) != 0UL)
    {
        status = ERROR_STATUS;
    }
    else if (STL_RRAM_ECC_BlockEquals(data, stlRramEcc_marker))
    {
        *present = true;
        status = OK_STATUS;
    }
    else if (((flags & STL_RRAM_ECC_FLAGS) != 0UL) || !STL_RRAM_ECC_BlockIsZero(data))
    {
        status = ERROR_RRAM_OTP_NOT_USABLE;
    }
    else
    {
        *present = false;
        status = OK_STATUS;
    }

    return status;
}


/* Writes the marker and checks that it reads back */
static uint8_t STL_RRAM_ECC_InjWriteMarker(RRAMC_Type* base, uint32_t addr)
{
    uint8_t status;
    bool present = false;
    cy_en_rram_status_t rramStatus = STL_RRAM_ECC_OtpWriteData(base, addr, stlRramEcc_marker);

    if (rramStatus != CY_RRAM_SUCCESS)
    {
        status = STL_RRAM_ECC_InjGetStatus(rramStatus);
    }
    else
    {
        status = STL_RRAM_ECC_InjReadMarker(base, addr, &present);
        if ((status == OK_STATUS) && !present)
        {
            status = ERROR_RRAM_OTP_NOT_USABLE;
        }
    }
    return status;
}


/* Writes the error patterns into the blocks that are not prepared */
static uint8_t STL_RRAM_ECC_InjPrepare(RRAMC_Type* base, uint32_t addr, const stl_rram_inj_state_t* state)
{
    uint8_t status = OK_STATUS;
    uint32_t blockIdx = 0UL;

    while ((blockIdx < STL_RRAM_INJ_BLOCKS) && (status == OK_STATUS))
    {
        const uint32_t blockAddr = STL_RRAM_ECC_InjGetBlockAddr(addr, blockIdx);
        cy_en_rram_status_t rramStatus = CY_RRAM_SUCCESS;

        if (state[blockIdx] == STL_RRAM_INJ_CLEAN)
        {
            rramStatus = STL_RRAM_ECC_OtpWritePattern(base, blockAddr, blockIdx);
        }
        if ((rramStatus == CY_RRAM_SUCCESS) &&
            ((state[blockIdx] == STL_RRAM_INJ_CLEAN) || (state[blockIdx] == STL_RRAM_INJ_PATTERN)))
        {
            rramStatus = STL_RRAM_ECC_OtpWriteZero(base, blockAddr);
        }
        if (rramStatus != CY_RRAM_SUCCESS)
        {
            status = STL_RRAM_ECC_InjGetStatus(rramStatus);
        }
        blockIdx++;
    }
    return status;
}


/* OK_STATUS if all four blocks are prepared, ERROR_STATUS otherwise */
static uint8_t STL_RRAM_ECC_InjAllPrepared(const stl_rram_inj_state_t* state)
{
    uint8_t status = OK_STATUS;

    for (uint32_t blockIdx = 0UL; blockIdx < STL_RRAM_INJ_BLOCKS; blockIdx++)
    {
        if (state[blockIdx] != STL_RRAM_INJ_PREPARED)
        {
            status = ERROR_STATUS;
        }
    }
    return status;
}


/*******************************************************************************
* Function Name: SelfTest_ECC_RRAM
*******************************************************************************/
uint8_t SelfTest_ECC_RRAM(uint32_t addr, bool allowPrepare)
{
    uint8_t status;
    stl_rram_region_t regionFirst = STL_RRAM_REGION_MAIN;
    stl_rram_region_t regionLast = STL_RRAM_REGION_MAIN;
    stl_rram_inj_state_t state[STL_RRAM_INJ_BLOCKS] = { STL_RRAM_INJ_UNKNOWN, STL_RRAM_INJ_UNKNOWN,
                                                        STL_RRAM_INJ_UNKNOWN, STL_RRAM_INJ_UNKNOWN };
    bool markerPresent = false;
    bool needsPrepare = false;
    bool unknown = false;
    bool fault = false;

    if (!STL_RRAM_Backend_GetRegion(addr, &regionFirst) || (regionFirst != STL_RRAM_REGION_GENERAL_OTP) ||
        !STL_RRAM_Backend_GetRegion(addr + (STL_RRAM_INJ_REGION_BYTES - CY_RRAM_BLOCK_SIZE_BYTES), &regionLast) ||
        (regionLast != STL_RRAM_REGION_GENERAL_OTP))
    {
        return ERROR_BAD_PARAM;
    }

    /* Step 1: read the marker and the four blocks and classify them */
    status = STL_RRAM_ECC_InjReadMarker(STL_RRAM_ECC_RRAMC, addr, &markerPresent);
    if (status == OK_STATUS)
    {
        status = STL_RRAM_ECC_InjClassifyAll(STL_RRAM_ECC_RRAMC, addr, state);
    }

    if (status != OK_STATUS)
    {
        return status;
    }

    for (uint32_t blockIdx = 0UL; blockIdx < STL_RRAM_INJ_BLOCKS; blockIdx++)
    {
        unknown = unknown || (state[blockIdx] == STL_RRAM_INJ_UNKNOWN);
        fault = fault || (state[blockIdx] == STL_RRAM_INJ_FAULT);
        needsPrepare = needsPrepare || (state[blockIdx] == STL_RRAM_INJ_CLEAN) ||
                       (state[blockIdx] == STL_RRAM_INJ_PATTERN);
    }

    if (unknown)
    {
        /* Nothing is written into a region with foreign content */
        status = ERROR_RRAM_OTP_NOT_USABLE;
    }
    else if (markerPresent)
    {
        /* The region was prepared, so a block without its error is a failure of the ECC */
        status = (fault || needsPrepare) ? ERROR_STATUS : OK_STATUS;
    }
    else if (fault)
    {
        status = ERROR_STATUS;
    }
    else if (needsPrepare && !allowPrepare)
    {
        status = ERROR_INCORRECT_USAGE_STATUS;
    }
    else
    {
        if (needsPrepare)
        {
            /* Step 2: prepare the blocks, step 3: read and check again */
            status = STL_RRAM_ECC_InjPrepare(STL_RRAM_ECC_RRAMC, addr, state);
            if (status == OK_STATUS)
            {
                status = STL_RRAM_ECC_InjClassifyAll(STL_RRAM_ECC_RRAMC, addr, state);
            }
            if (status == OK_STATUS)
            {
                status = STL_RRAM_ECC_InjAllPrepared(state);
            }
        }

        /* The marker is written last, only after a successful check. A region that was
         * prepared before the marker existed passes without it if writing is not allowed. */
        if ((status == OK_STATUS) && allowPrepare)
        {
            status = STL_RRAM_ECC_InjWriteMarker(STL_RRAM_ECC_RRAMC, addr);
        }
    }

    return status;
}


#endif /* defined(CY_IP_MXS22RRAMC) && (CY_IP_MXS22RRAMC_VERSION == 1u) */
