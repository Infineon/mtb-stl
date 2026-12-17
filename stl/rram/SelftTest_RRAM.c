#include "cy_pdl.h"

#include "SelfTest_RRAM.h"
#include "SelfTest_ErrorInjection.h"
#include "SelfTest_CRC_calc.h"

#if defined(CY_IP_MXS22RRAMC)

#if (RRAM_TEST_MODE == RRAM_TEST_FLETCHER64)
static uint64_t expected_checksum;
static uint64_t current_checksum;
#elif (RRAM_TEST_MODE == RRAM_TEST_CRC32)
static uint32_t expected_checksum;
static uint32_t current_checksum;
#endif
static uint32_t start_address;
static uint32_t current_address;
static uint32_t end_address;
static bool init_called = false;
static uint8_t rram_buffer[CY_RRAM_BLOCK_SIZE_BYTES];

/* Pause between two attempts to take the RRAM lock */
#define STL_RRAM_RETRY_PAUSE_US     (1U)

/* The driver does not wait for the RRAM lock; repeat the read until the lock is free */
static cy_en_rram_status_t STL_RRAM_ReadBlock(uint32_t addr)
{
    cy_en_rram_status_t status = CY_RRAM_ACQUIRE_PC_LOCK_FAIL;
    uint32_t attempt = 0U;

    while ((attempt < STL_RRAM_LOCK_TIMEOUT_US) && (status == CY_RRAM_ACQUIRE_PC_LOCK_FAIL))
    {
        status = Cy_RRAM_TSReadByteArray(STL_RRAM_RRAMC, addr, rram_buffer, CY_RRAM_BLOCK_SIZE_BYTES);
        if (status == CY_RRAM_ACQUIRE_PC_LOCK_FAIL)
        {
            Cy_SysLib_DelayUs(STL_RRAM_RETRY_PAUSE_US);
        }
        attempt++;
    }
    return status;
}


/*******************************************************************************
* Function Name: SelfTest_RRAM_Init
*******************************************************************************
*
* Initializes the RRAM self-test state for a user-selected address range.
*
* \param startAddress
* Start address of the RRAM range to be tested. Should be a multiple of \c CY_RRAM_BLOCK_SIZE_BYTES .<br>
*
* \param endAddress
* End address of the RRAM range to be tested. Should be a multiple of \c CY_RRAM_BLOCK_SIZE_BYTES .<br>
*
* \param expectedChecksum
* Expected checksum value for the selected RRAM range. The value width matches
* the configured checksum mode: CRC-32 or Fletcher-64.<br>
*
* \return
*  \ref OK_STATUS (0) when the initialization succeeds.<br>
*  \ref ERROR_BAD_PARAM (9) when the range is invalid. A failed call also invalidates
*  the previous initialization: \ref SelfTest_RRAM_Checksum returns \ref ERROR_BAD_PARAM
*  until a call of this function succeeds.
*
*******************************************************************************/
uint8_t SelfTest_RRAM_Init(uint32_t startAddress, uint32_t endAddress,
                           uint64_t expectedChecksum)
{
    uint8_t status = OK_STATUS;

    init_called = false;

    if (startAddress >= endAddress)
    {
        status = ERROR_BAD_PARAM;
    }

    if (status == OK_STATUS)
    {
        uint32_t start_remainder = startAddress % CY_RRAM_BLOCK_SIZE_BYTES;
        uint32_t end_remainder = endAddress % CY_RRAM_BLOCK_SIZE_BYTES;
        uint32_t block_count = (endAddress - startAddress) / CY_RRAM_BLOCK_SIZE_BYTES;
        if ((start_remainder != 0U) || (end_remainder != 0U) || (block_count == 0U))
        {
            status = ERROR_BAD_PARAM;
        }
    }

    if (status == OK_STATUS)
    {
        start_address = startAddress;
        current_address = start_address;
        end_address = endAddress;
        #if (RRAM_TEST_MODE == RRAM_TEST_FLETCHER64)
        expected_checksum = expectedChecksum;
        current_checksum = FLETCHER64_INIT_VALUE;
        #elif (RRAM_TEST_MODE == RRAM_TEST_CRC32)
        expected_checksum = (uint32_t)expectedChecksum;
        current_checksum = CRC32_INIT_VALUE;
        #endif
        init_called = true;
    }
    return status;
}


/*******************************************************************************
* Function Name: SelfTest_RRAM_Checksum
*******************************************************************************
*
* Reads the configured RRAM range block by block and updates the running checksum
* selected by the module configuration. The function reports progress until the
* final block is processed and then compares the accumulated checksum with the
* expected reference value.
*
* \param rramBlocksToTest
* Number of RRAM blocks to process during this call.<br>
*
* \return
*  \ref PASS_STILL_TESTING_STATUS (2) while the test is still running.<br>
*  \ref PASS_COMPLETE_STATUS (3) when the checksum matches the expected result.<br>
*  \ref ERROR_STATUS (1) on a checksum mismatch or an uncorrectable ECC error.<br>
*  \ref ERROR_BAD_PARAM (9) without a successful initialization, for 0 blocks,
*  or when the RRAM driver rejects the range.<br>
*  \ref MTB_STL_ERROR_TIMEOUT (10) when the RRAM lock is not available in time or the RRAM
*  controller stays busy after the lock was taken.
*
*******************************************************************************/
uint8_t SelfTest_RRAM_Checksum(uint32_t rramBlocksToTest)
{
    uint8_t status = PASS_STILL_TESTING_STATUS;
    uint32_t blocks_num = rramBlocksToTest;

    if ((init_called == false) || (blocks_num == 0U))
    {
        return ERROR_BAD_PARAM;
    }

    /* The first call after the end of a pass or after an error starts a new pass */
    if (current_address == end_address)
    {
        if (SelfTest_RRAM_Init(start_address, end_address, expected_checksum) != OK_STATUS)
        {
            return ERROR_BAD_PARAM;
        }
    }

    uint32_t blocks_left = (end_address - current_address) / CY_RRAM_BLOCK_SIZE_BYTES;

    if (blocks_left < blocks_num)
    {
        blocks_num = blocks_left;
    }

    uint32_t i = 0U;

    while ((i < blocks_num) && (status == PASS_STILL_TESTING_STATUS))
    {
        cy_en_rram_status_t rram_status = STL_RRAM_ReadBlock(current_address);

        if (rram_status == CY_RRAM_SUCCESS)
        {
            #if (RRAM_TEST_MODE == RRAM_TEST_FLETCHER64)
            current_checksum = SelfTests_Fletcher64_ACC(current_checksum,
                                                        rram_buffer,
                                                        CY_RRAM_BLOCK_SIZE_BYTES);
            #elif (RRAM_TEST_MODE == RRAM_TEST_CRC32)
            current_checksum = SelfTests_CRC32_ACC(current_checksum, (uint32_t)rram_buffer,
                                                   CY_RRAM_BLOCK_SIZE_BYTES);
            #endif
            current_address += CY_RRAM_BLOCK_SIZE_BYTES;
        }
        else if ((rram_status == CY_RRAM_ACQUIRE_PC_LOCK_FAIL) ||
                 (rram_status == CY_RRAM_OPERATION_TIME_OUT_ERROR))
        {
            /* Not a memory failure; the next call reads the same block again */
            status = MTB_STL_ERROR_TIMEOUT;
        }
        else
        {
            status = (rram_status == CY_RRAM_ECC_FAIL) ? ERROR_STATUS : ERROR_BAD_PARAM;
            current_address = end_address;
        }
        i++;
    }

    if ((status == PASS_STILL_TESTING_STATUS) && (current_address == end_address))
    {
        #if (ERROR_IN_RRAM == 1)
        current_checksum ^= 1U;
        #endif

        status = (expected_checksum == current_checksum) ? PASS_COMPLETE_STATUS : ERROR_STATUS;
    }

    return status;
}


#endif // if defined(CY_IP_MXS22RRAMC)
