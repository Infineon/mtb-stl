/*******************************************************************************
* File Name: SelfTest_CRC_calc.h
*
* Description:
*  This file provides function prototypes and constants of the CRC-16, CRC-32
*  and Fletcher-64 checksum functions.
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
/**
 * \defgroup group_crc CRC (CRC STL module)
 * \{
 *
 * The CRC module provides the CRC-16, CRC-32 and Fletcher-64 checksum functions.
 *
 * \section group_crc_more_information More Information
 *
 * These functions are used by the various modules for calculating the CRC.
 * The application can also call them directly, for example, to check the
 * integrity of a memory range against a reference value calculated at
 * development time.
 *
 * \section group_crc_crc32 CRC-32 algorithm
 *
 * \ref SelfTests_CRC32, \ref SelfTests_CRC32_ACC and \ref SelfTests_CRC32_Byte
 * implement a table-driven 32-bit CRC with the following parameters:
 *
 * <table class="doxtable">
 *   <tr><th>Parameter</th><th>Value</th></tr>
 *   <tr><td>Width</td><td>32</td></tr>
 *   <tr><td>Polynomial (as used in the MSB-first table)</td><td>0xEDB88320</td></tr>
 *   <tr><td>Initial value</td><td>0xFFFFFFFF (\ref CRC32_INIT_VALUE)</td></tr>
 *   <tr><td>Input reflected</td><td>No (MSB-first)</td></tr>
 *   <tr><td>Output reflected</td><td>No</td></tr>
 *   <tr><td>Final XOR</td><td>0x00000000</td></tr>
 *   <tr><td>Check value (CRC of ASCII "123456789")</td><td>0x8B120840</td></tr>
 * </table>
 *
 * This algorithm is not one of the standard CRC-32 presets (for example,
 * CRC-32/ISO-HDLC or CRC-32/MPEG-2). Calculate the reference value with the
 * parameters above and verify the tool with the check value. For any non-empty
 * input, the 5 least significant bits of the result are always 0. All single-bit
 * errors in the checked range are detected.
 *
 * Bit-level equivalent for one byte \c b :
 * \code
 * crc ^= (uint32_t)b << 24;
 * for (uint32_t bit = 0UL; bit < 8UL; bit++)
 * {
 *     crc = ((crc & 0x80000000UL) != 0UL) ? ((crc << 1) ^ 0xEDB88320UL) : (crc << 1);
 * }
 * \endcode
 *
 * \defgroup group_crc_macros Macros
 * \defgroup group_crc_functions Functions
 */

#if !defined(SELFTEST_CRC_CALC_H)
    #define SELFTEST_CRC_CALC_H

#include "cy_pdl.h"

/** \addtogroup group_crc_macros
 * \{
 */

/** CRC mask */
#define CRC_MASK    0x00FFu

/** Initial value for CRC-32*/
#define CRC32_INIT_VALUE        (0xFFFFFFFFUL)

/** Initial value for CRC-16 */
#define CRC16_CCITT_INIT_VALUE    (0x0000U)

/** Initial value for Fletcher-64 checksum */
#define FLETCHER64_INIT_VALUE    ((uint64_t)0xFFFFFFFFFFFFFFFFULL)

/** Maximum number of 32-bit sums before reduction in the Fletcher-64 block algorithm */
#define FLETCHER_64_MAX_BLOCK      (359u)

/** Byte size of the largest Fletcher-64 block processed in one reduction pass */
#define FLETCHER_64_MAX_BLOCK_BYTES    (FLETCHER_64_MAX_BLOCK * 4u)
/** \} group_crc_macros */

/**
 * \addtogroup group_crc_functions
 * \{
 */

/*******************************************************************************
* Function Name: SelfTests_CRC16_CCITT
****************************************************************************//**
*
* This function calculates the CRC of the memory area defined in the parameters "BaseAdress"
* and "len".
*
* \param BaseAdress
* The address from which to calculate the CRC.
*
* \param len
* The length of the area for CRC calculation.
*
* \return
*  The calculated CRC value.
*
*******************************************************************************/
uint16_t SelfTests_CRC16_CCITT(uint32_t BaseAdress, uint16_t len);


/*******************************************************************************
* Function Name: SelfTests_CRC16_CCITT_ACC
****************************************************************************//**
*
* This function calculates the CRC of the area defined in the parameters "BaseAdress"
* and "len".
*
* \param crc
* The current CRC.
*
* \param BaseAdress
* The address from which to calculate the CRC.
*
* \param len
* The length of the area for CRC calculation.
*
* \return
* The calculated CRC value.
*
*
*******************************************************************************/
uint16_t SelfTests_CRC16_CCITT_ACC(uint16_t crc, uint32_t BaseAdress, uint16_t len);

/*******************************************************************************
* Function Name: SelfTests_CRC16_CCITT_Byte
****************************************************************************//**
*
* This function calculates CRC of one byte "val"
*
* \param crc
* The current CRC.
*
* \param val
* The value to calculate the CRC for.
*
* \return
* The calculated CRC value.
*
*
*******************************************************************************/
uint16_t SelfTests_CRC16_CCITT_Byte(uint16_t crc, uint8_t val);

/*******************************************************************************
* Function Name: SelfTests_CRC32
****************************************************************************//**
*
* This function calculates CRC of memory area defined in parameters "BaseAdress"
* and "len"
*
* \param BaseAdress
* The address from which to calculate the CRC.
*
* \param len
* The length of the area for CRC calculation.
*
* \return
* The calculated CRC value.
*
* \note
* The CRC parameters are described in \ref group_crc_crc32. The function does
* not check the address range: the range must be readable by the calling core.
*
*
*******************************************************************************/
uint32_t SelfTests_CRC32(uint32_t BaseAdress, uint32_t len);

/*******************************************************************************
* Function Name: SelfTests_CRC32_ACC
****************************************************************************//**
*
* This function calculates CRC of memory area defined in parameters "BaseAdress"
* and "len"
*
* \param crc
* The current CRC.
*
* \param BaseAdress
* The address from which to calculate the CRC.
*
* \param len
* The length of the area for CRC calculation.
*
* \return
* The calculated CRC value.
*
* \note
* The CRC parameters are described in \ref group_crc_crc32. To process a range in
* chunks, pass \ref CRC32_INIT_VALUE as \c crc for the first chunk and the
* returned value for each next chunk. The result is the same as one call of
* \ref SelfTests_CRC32 for the whole range. The function does not check the
* address range: the range must be readable by the calling core.
*
*
*******************************************************************************/
uint32_t SelfTests_CRC32_ACC(uint32_t crc, uint32_t BaseAdress, uint32_t len);

/*******************************************************************************
* Function Name: SelfTests_CRC32_Byte
****************************************************************************//**
*
*  This function calculates CRC of one byte "val"
*
* \param crc
* The current CRC.
*
* \param val
* The value to calculate the CRC for.
*
* \return
* The calculated CRC value.
*
* \note
* The CRC parameters are described in \ref group_crc_crc32.
*
*
*******************************************************************************/
uint32_t SelfTests_CRC32_Byte(uint32_t crc, uint8_t val);

/*******************************************************************************
* Function Name: SelfTests_Fletcher64
****************************************************************************//**
*
* This function calculates the Fletcher-64 checksum for a memory buffer.
* The algorithm maintains two running checksum values: A accumulates the data
* and B accumulates the running A total, which makes the result sensitive to
* byte order and certain common data corruptions.
*
* The implementation follows the optimized block approach used by the Flash
* self-test: it accumulates up to FLETCHER_64_MAX_BLOCK words per block, performs
* a reduction to 32 bits, and then combines the final A and B sums into a 64-bit
* checksum.
*
* \param buffer
* Pointer to the data for which the checksum is calculated.
*
* \param len
* Length of the data buffer in bytes. Should always be a multiple of four.
*
* \return
* The calculated Fletcher-64 checksum value.
*
*******************************************************************************/
uint64_t SelfTests_Fletcher64(uint8_t const* buffer, uint32_t len);

/*******************************************************************************
* Function Name: SelfTests_Fletcher64_ACC
****************************************************************************//**
*
* This function calculates the Fletcher-64 checksum of a memory buffer with a
* provided initial checksum value. This is useful when a checksum must be
* continued across multiple blocks or when a known seed must be used.
*
* \param init_checksum
* Initial 64-bit checksum value to use as the starting point for A and B.
*
* \param buffer
* Pointer to the data for which the checksum is calculated.
*
* \param len
* Length of the data buffer in bytes. Should always be a multiple of four.
*
* \return
* The calculated Fletcher-64 checksum value.
*
*******************************************************************************/
uint64_t SelfTests_Fletcher64_ACC(uint64_t init_checksum, uint8_t const* buffer, uint32_t len);


/** \} group_crc_functions */

/** \} group_crc */

#endif /* End __SelfTest_CRC_calc_h */


/* [] END OF FILE */
