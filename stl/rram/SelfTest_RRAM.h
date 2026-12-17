/***************************************************************************//**
 * \file SelfTest_RRAM.h
 * \version 1.0.0
 *
 * This file provides the public interface for the RRAM self-test module.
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

/**
 * \defgroup group_rram RRAM (RRAM STL module)
 * \{
 *
 * The RRAM self-test validates a user-defined section of RRAM by reading each
 * block, accumulating the configured checksum algorithm, and comparing the final
 * checksum against the expected value. This provides a compact integrity check
 * for nonvolatile data stored in the RRAM array.
 *
 * \section group_rram_more_information More Information
 *
 * The API initializes the test with a start address, end address, and expected
 * checksum. Each subsequent call reads a configurable number of RRAM blocks,
 * updates the running checksum according to the selected algorithm, and returns a
 * running status until the final block is processed. If the final checksum matches
 * the expected value, the API reports a pass; otherwise it reports a failed test
 * or a read error.
 *
 * Each block is read with the tearing-safe read of the RRAM driver: the RRAM
 * controller checks the ECC of the block, and the CPU then reads the block at the
 * given address. The core that calls the test must have read access to that
 * address: use the alias that matches the security state of the core, and a
 * region that the MPC configuration assigns to the core.
 *
 * \note The RRAM lock is shared with every other RRAM user (for example another
 * CPU that writes RRAM). A write holds the lock for its whole duration. The test
 * makes at most \ref STL_RRAM_LOCK_TIMEOUT_US attempts to take it and then returns
 * \ref MTB_STL_ERROR_TIMEOUT without losing its position. Use a small number of
 * blocks per call so that writers of other CPUs are not starved. The application
 * should limit the number of consecutive timeouts.
 *
 * \defgroup group_rram_macros Macros
 * \defgroup group_rram_functions Functions
 */

#if !defined(SELFTEST_RRAM_H)
    #define SELFTEST_RRAM_H

#include "cy_pdl.h"
#include "SelfTest_common.h"

#if defined(CY_IP_MXS22RRAMC) || defined(CY_DOXYGEN)

/** \addtogroup group_rram_macros
 * \{
 */

/** Select the CRC-32 checksum algorithm for the RRAM self-test. */
#define RRAM_TEST_CRC32          (0u)

/** Select the Fletcher-64 checksum algorithm for the RRAM self-test. */
#define RRAM_TEST_FLETCHER64     (1u)

/** Choose the active checksum implementation used by the RRAM self-test. */
#ifndef RRAM_TEST_MODE
#define RRAM_TEST_MODE           (RRAM_TEST_CRC32)
#endif

/** Maximum number of lock attempts of one block read; each attempt takes about
 *  1.5 us, so the default (1000) blocks the caller for 1.5 ms at most when another
 *  CPU holds the RRAM lock. A call that does not get the lock returns
 *  \ref MTB_STL_ERROR_TIMEOUT and keeps its position. */
#ifndef STL_RRAM_LOCK_TIMEOUT_US
#define STL_RRAM_LOCK_TIMEOUT_US (1000U)
#endif

/** Register base of the RRAM controller that the test uses. The default is the
 *  non-secure alias of \c RRAMC0, so the test works in a non-secure and in a
 *  secure build alike: the RRAMC regions of the PPC are non-secure in the default
 *  BSP, and a secure code reaches a non-secure region only through its non-secure
 *  alias. Define it as \c RRAMC0 before the include if the RRAMC regions of the
 *  PPC are configured as secure. */
#ifndef STL_RRAM_RRAMC
#define STL_RRAM_RRAMC           ((RRAMC_Type*)(RRAMC0_BASE & ~((uint32_t)CY_RRAM_S_OFFSET_MASK)))
#endif

/** \} group_rram_macros */

/** \addtogroup group_rram_functions
 * \{
 */

/*******************************************************************************
* Function Name: SelfTest_RRAM_Init
****************************************************************************//**
*
* Initializes the RRAM self-test state for a user-selected address range.
*
* \param startAddress
* Start address of the RRAM range to be tested. Should be a multiple of \c CY_RRAM_BLOCK_SIZE_BYTES <br>
*
* \param endAddress
* End address of the RRAM range to be tested. Should be a multiple of \c CY_RRAM_BLOCK_SIZE_BYTES <br>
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
                           uint64_t expectedChecksum);

/*******************************************************************************
* Function Name: SelfTest_RRAM_Checksum
****************************************************************************//**
*
* Reads the selected RRAM region in blocks and accumulates the configured
* checksum (CRC-32 or Fletcher-64). The function keeps track of a running
* checksum and returns the intermediate status until the final block is processed.
* If this function is called again after the end of a pass or after
* \ref ERROR_STATUS, the test starts a new pass over the same RRAM region.
*
* \param rramBlocksToTest
* Number of RRAM blocks to read on this call.<br>
*
* \return
*  \ref PASS_STILL_TESTING_STATUS (2) - test is still in progress.<br>
*  \ref PASS_COMPLETE_STATUS (3) - test completed successfully.<br>
*  \ref ERROR_STATUS (1) - checksum mismatch, or a block with an uncorrectable
*  ECC error.<br>
*  \ref ERROR_BAD_PARAM (9) - no successful \ref SelfTest_RRAM_Init, 0 blocks,
*  or the RRAM driver rejects the range.<br>
*  \ref MTB_STL_ERROR_TIMEOUT (10) - the RRAM lock was not available in time, or
*  the RRAM controller stayed busy after the lock was taken; the next call reads
*  the same block again. A series of consecutive timeouts can mean a hardware
*  failure of the RRAM.<br>
*
*******************************************************************************/
uint8_t SelfTest_RRAM_Checksum(uint32_t rramBlocksToTest);

/** \} group_rram_functions */

/** \} group_rram */

#endif /* defined(CY_IP_MXS22RRAMC) || defined(CY_DOXYGEN) */

#endif /* SELFTEST_RRAM_H */
