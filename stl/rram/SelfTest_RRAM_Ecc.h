/***************************************************************************//**
 * \file SelfTest_RRAM_Ecc.h
 * \version 1.0.0
 *
 * This file provides the public interface for the RRAM ECC monitoring module.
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
 * \defgroup group_rram_ecc RRAM ECC monitoring (RRAM ECC STL module)
 * \{
 *
 * The RRAM ECC monitoring reads a user-defined range of RRAM block by block and
 * reports the ECC status of every 16-byte block: corrected errors (1, 2 or 3
 * bits), uncorrectable errors and address mismatch errors. It does not compare
 * any data and does not provoke any error.
 *
 * \section group_rram_ecc_more_information More Information
 *
 * Each block is read with the indirect write sequence of the RRAM controller
 * without starting the write, and the ECC status flags of that internal read are
 * taken while the RRAM PC lock is held. An uncorrectable block or an address
 * mismatch is therefore reported without a bus fault, and a corrected error,
 * which an ordinary read does not show, is reported too.
 *
 * Use the API like \ref SelfTest_SRAM_March_Runtime(): the application owns the
 * state of the scan (\ref stl_rram_ecc_state_t), passes it to every call of
 * SelfTest_RRAM_Ecc_Scan() together with the range, and reads the findings from it.
 * Call the function repeatedly with a small number of blocks per call.
 *
 * \note The RRAM lock is shared with every other RRAM user (for example another
 * CPU that writes RRAM). A write holds the lock for its whole duration. This
 * module makes at most \ref STL_RRAM_ECC_LOCK_TIMEOUT_US attempts to take it and
 * returns \ref MTB_STL_ERROR_TIMEOUT without losing its position. Use a small
 * number of blocks per call so that writers of other CPUs are not starved. A block
 * that returns \ref MTB_STL_ERROR_TIMEOUT is not checked: the application should
 * limit the number of consecutive timeouts.
 *
 * \note Supported memory: the MAIN NVM region and the General OTP region of
 * the RRAM controller IP version 1 (PSOC Edge E84). Do not include the OTP blocks
 * that the RRAM ECC injection test uses: they contain errors on purpose.
 *
 * \defgroup group_rram_ecc_macros Macros
 * \defgroup group_rram_ecc_data_structures Data Structures
 * \defgroup group_rram_ecc_functions Functions
 * \defgroup group_rram_ecc_injection ECC injection test on prepared OTP blocks
 */

#if !defined(SELFTEST_RRAM_ECC_H)
    #define SELFTEST_RRAM_ECC_H

#include "cy_pdl.h"
#include "SelfTest_common.h"

#if (defined(CY_IP_MXS22RRAMC) && (CY_IP_MXS22RRAMC_VERSION == 1u)) || defined(CY_DOXYGEN)

/** \addtogroup group_rram_ecc_macros
 * \{
 */

/** Maximum number of lock attempts of one block read; each attempt takes about
 *  1.5 us, so the default (1000) blocks the caller for 1.5 ms at most when another
 *  CPU holds the RRAM PC lock. The lock is held for the whole duration of an
 *  RRAM write (a write of 4 KB held it for about 15 ms on PSOC Edge E84). A larger
 *  value does not cover more blocks: the module reads a block whenever the lock is
 *  free, and a call that does not get it returns \ref MTB_STL_ERROR_TIMEOUT and
 *  keeps its position. Choose a larger value only if blocking the caller for
 *  longer is acceptable. */
#ifndef STL_RRAM_ECC_LOCK_TIMEOUT_US
#define STL_RRAM_ECC_LOCK_TIMEOUT_US    (1000U)
#endif

/** Register base of the RRAM controller that the module uses. The default is the
 *  non-secure alias of \c RRAMC0, so the module works in a non-secure and in a
 *  secure build alike: the RRAMC regions of the PPC are non-secure in the default
 *  BSP, and a secure code reaches a non-secure region only through its non-secure
 *  alias. Define it as \c RRAMC0 before the include if the RRAMC regions of the
 *  PPC are configured as secure. */
#ifndef STL_RRAM_ECC_RRAMC
#define STL_RRAM_ECC_RRAMC              ((RRAMC_Type*)(RRAMC0_BASE & ~CY_RRAM_S_OFFSET_MASK))
#endif

/** \} group_rram_ecc_macros */

/** \addtogroup group_rram_ecc_data_structures
 * \{
 */

/** State and findings of a scan of a range with SelfTest_RRAM_Ecc_Scan(). The
 *  application owns it: initialize it to zero (for example <c>= { 0 }</c>) before the first call, keep
 *  it and the range unchanged between the calls of one scan, and do not write to it. The
 *  counters are those of the pass so far; they are complete when the call returns
 *  \ref PASS_COMPLETE_STATUS, or \ref ERROR_STATUS at the end of the pass. */
typedef struct
{
    uint32_t currentAddress;            /**< Address of the next block to read; 0 starts a new pass. */
    uint32_t corrected1Bit;             /**< Blocks with a corrected 1-bit error. */
    uint32_t corrected2Bit;             /**< Blocks with a corrected 2-bit error. */
    uint32_t corrected3Bit;             /**< Blocks with a corrected 3-bit error. */
    uint32_t uncorrectableBlocks;       /**< Blocks with an uncorrectable error (4 or more bits). */
    uint32_t addressMismatchBlocks;     /**< Blocks with an ECC address mismatch. */
    uint32_t firstFaultyAddress;        /**< Address of the first uncorrectable or address mismatch block;
                                             valid if one of the two counters above is not 0. */
} stl_rram_ecc_state_t;

/** \} group_rram_ecc_data_structures */

/** \addtogroup group_rram_ecc_functions
 * \{
 */

/*******************************************************************************
* Function Name: SelfTest_RRAM_Ecc_Scan
****************************************************************************//**
*
* Reads the next blocks of the range and records their ECC status in the state.
* A call after the last block of a pass starts a new pass and clears the
* counters of the state, so copy the findings of a pass before that call.
*
* \param startAddress
* Start address of the range. Must be a multiple of \c CY_RRAM_BLOCK_SIZE_BYTES.
*
* \param endAddress
* End address of the range (exclusive). Must be a multiple of
* \c CY_RRAM_BLOCK_SIZE_BYTES and greater than \p startAddress. The whole range
* must lie in the MAIN NVM region or in the General OTP region. Pass the same
* range on every call of one scan.
*
* \param state
* State and findings of the scan, zero before the first call (see
* \ref stl_rram_ecc_state_t). Must not be NULL.
*
* \param rramBlocksToTest
* Number of 16-byte blocks to read on this call. Must not be 0.
*
* \return
*  \ref PASS_STILL_TESTING_STATUS (2) - the range is not finished, nothing
*  uncorrectable so far.<br>
*  \ref PASS_COMPLETE_STATUS (3) - the whole range was read and no block with an
*  uncorrectable error or an address mismatch was found in the pass. Corrected
*  errors may be in the state.<br>
*  \ref ERROR_STATUS (1) - a block with an uncorrectable error or an address
*  mismatch was found in this call, or this call finished a pass in which an
*  earlier call had found one. The scan continues after that block.<br>
*  \ref MTB_STL_ERROR_TIMEOUT (10) - the RRAM lock was not available after
*  \ref STL_RRAM_ECC_LOCK_TIMEOUT_US attempts, or the RRAM did not become idle. The
*  position is kept; this is not an ECC failure. A series of consecutive timeouts
*  can mean a hardware failure of the RRAM.<br>
*  \ref ERROR_BAD_PARAM (9) - \p state is NULL, \p rramBlocksToTest is 0, the
*  range is misaligned, empty or not in a supported region, or the position in
*  \p state does not belong to the range.
*
*******************************************************************************/
uint8_t SelfTest_RRAM_Ecc_Scan(uint32_t startAddress, uint32_t endAddress, stl_rram_ecc_state_t* state,
                               uint32_t rramBlocksToTest);

/** \} group_rram_ecc_functions */

/**
 * \addtogroup group_rram_ecc_injection
 * \{
 */

/*******************************************************************************
* Function Name: SelfTest_ECC_RRAM
****************************************************************************//**
*
* Checks that the RRAM ECC detects 1, 2, 3 and 4 bit errors, using four blocks
* of the General OTP that hold known errors. The region is five consecutive
* 16-byte blocks (80 bytes): a marker block followed by the blocks with 1, 2, 3
* and 4 wrong bits. If a block is not prepared yet and \p allowPrepare is true,
* the call writes the error patterns first and then the marker (permanent: 80
* bytes of OTP are used for the life of the device).
*
* The call reads the region and checks the result. If a block is not prepared
* and \p allowPrepare is true, it prepares the block, reads and checks it again
* and writes the marker. Once the marker exists, a block without its error is
* always reported as \ref ERROR_STATUS and nothing is written, so a failure of
* the ECC cannot be mistaken for a region that was never prepared. A region that
* was prepared without a marker passes, and gets the marker on the next call
* with \p allowPrepare true. A bit that the ECC corrected in the marker block
* is not a failure as long as the block still reads as the marker. Do not include the region
* in a range of SelfTest_RRAM_Checksum() or SelfTest_RRAM_Ecc_Scan(): the 4-bit
* block is uncorrectable by design.
*
* \param addr
* Start address of the region in the General OTP (the marker block), a multiple of
* \c CY_RRAM_BLOCK_SIZE_BYTES. The application selects the free blocks.
*
* \param allowPrepare
* true: a region that is not prepared is written (irreversible).
* false: the call never writes.
*
* \return
*  \ref OK_STATUS (0) - all four blocks gave the expected result.<br>
*  \ref ERROR_STATUS (1) - the ECC flags or the read result of a block do not
*  match the prepared error, a block of a region with a marker is not
*  prepared, or the marker block has an uncorrectable error or an address
*  mismatch. This is the only ECC failure.<br>
*  \ref ERROR_INCORRECT_USAGE_STATUS (4) - the region is not prepared and
*  \p allowPrepare is false; nothing was written.<br>
*  \ref ERROR_BAD_PARAM (9) - misaligned address or the region is not inside the
*  General OTP.<br>
*  \ref MTB_STL_ERROR_TIMEOUT (10) - the RRAM lock or the RRAM was not available
*  in time. Call again later; a series of consecutive timeouts can mean a
*  hardware failure of the RRAM.<br>
*  \ref ERROR_RRAM_OTP_NOT_USABLE (11) - the region holds foreign content (the
*  marker block holds other data, or zero data with a corrected error, which is a
*  block with an injected error of another region), or the preparation or marker
*  write failed. Select another region.
*
*******************************************************************************/
uint8_t SelfTest_ECC_RRAM(uint32_t addr, bool allowPrepare);

/** \} group_rram_ecc_injection */

/** \} group_rram_ecc */

#endif /* (defined(CY_IP_MXS22RRAMC) && (CY_IP_MXS22RRAMC_VERSION == 1u)) || defined(CY_DOXYGEN) */

#endif /* SELFTEST_RRAM_ECC_H */
