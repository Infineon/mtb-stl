/***************************************************************************//**
 * \file SelfTest_RRAM_Ecc_Backend.h
 * \version 1.0.0
 *
 * Internal interface of the RRAM ECC modules to the RRAM controller hardware.
 * This is not a public API of the library.
 *
 * The functions of this interface stand in for RRAM driver (PDL) functions that
 * do not exist yet. When the driver provides them, only SelfTest_RRAM_Ecc_Backend.c
 * has to change; the test logic in SelfTest_RRAM_Ecc.c stays as it is:
 *
 *   STL_RRAM_Backend_GetBlockEccStatus()  -> Cy_RRAM_GetBlockEccStatus()
 *   STL_RRAM_Backend_OtpOverwriteBlock()  -> Cy_RRAM_OtpOverwriteBlock()
 *   STL_RRAM_Backend_GetRegion()          -> Cy_RRAM_GetNVMRegionInfo() and
 *                                            Cy_RRAM_GetOTPSubRegionInfo()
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

#if !defined(SELFTEST_RRAM_ECC_BACKEND_H)
    #define SELFTEST_RRAM_ECC_BACKEND_H

#include "cy_pdl.h"

#if defined(CY_IP_MXS22RRAMC) && (CY_IP_MXS22RRAMC_VERSION == 1u)

/** \cond INTERNAL */

/* NVM_STATUS flags describing the most recent read of a new block */
#define STL_RRAM_ECC1_FLAG      (RRAMC_RRAM_SFR_NVM_STATUS_ECC1MRD_Msk)
#define STL_RRAM_ECC2_FLAG      (RRAMC_RRAM_SFR_NVM_STATUS_ECC2MRD_Msk)
#define STL_RRAM_ECC3_FLAG      (RRAMC_RRAM_SFR_NVM_STATUS_ECC3MRD_Msk)
#define STL_RRAM_ECC4_FLAG      (RRAMC_RRAM_SFR_NVM_STATUS_ECC4MRD_Msk)
#define STL_RRAM_ECCA_FLAG      (RRAMC_RRAM_SFR_NVM_STATUS_ECCAMRD_Msk)
#define STL_RRAM_ECC_FLAGS      (STL_RRAM_ECC1_FLAG | STL_RRAM_ECC2_FLAG | STL_RRAM_ECC3_FLAG | \
                                 STL_RRAM_ECC4_FLAG | STL_RRAM_ECCA_FLAG)

typedef enum
{
    STL_RRAM_REGION_MAIN        = 0,
    STL_RRAM_REGION_GENERAL_OTP = 1
} stl_rram_region_t;

/*******************************************************************************
* Function Name: STL_RRAM_Backend_GetRegion
****************************************************************************//**
*
* Tells which supported region the 16-byte block at \p addr belongs to. The
* address can be a non-secure or a secure alias address.
*
* \param addr
* Block address, 16-byte aligned.
*
* \param region
* Receives the region of the block. Can be NULL.
*
* \return
* true if the whole block lies in the MAIN region or in the General OTP.
*
*******************************************************************************/
bool STL_RRAM_Backend_GetRegion(uint32_t addr, stl_rram_region_t* region);

/*******************************************************************************
* Function Name: STL_RRAM_Backend_GetBlockEccStatus
****************************************************************************//**
*
* Reads the 16-byte block at \p addr with the indirect write sequence of the RRAM
* controller without starting the write, and returns the ECC flags of that
* internal read. The flags are taken inside the RRAM PC lock, which the function
* takes the way the RRAM driver does (hardware PC_LOCK and, if the erratum
* workaround is compiled in, the IPC semaphore). The block data is not returned.
*
* \param base
* RRAM controller.
*
* \param addr
* Block address, 16-byte aligned, non-secure or secure alias.
*
* \param eccFlags
* Receives the \ref STL_RRAM_ECC_FLAGS bits of NVM_STATUS of the read.
*
* \return
* CY_RRAM_SUCCESS, CY_RRAM_BAD_PARAM (address or pointer),
* CY_RRAM_ACQUIRE_PC_LOCK_FAIL (lock not available within
* STL_RRAM_ECC_LOCK_TIMEOUT_US) or CY_RRAM_OPERATION_TIME_OUT_ERROR (the RRAM did
* not become idle).
*
*******************************************************************************/
cy_en_rram_status_t STL_RRAM_Backend_GetBlockEccStatus(RRAMC_Type* base, uint32_t addr, uint32_t* eccFlags);

/*******************************************************************************
* Function Name: STL_RRAM_Backend_OtpOverwriteBlock
****************************************************************************//**
*
* Writes the 16-byte block of the General OTP at \p addr with \p data as it is.
* Cy_RRAM_OtpWriteBlock() cannot do it: the driver ORs the new data into the old
* content of an OTP block. The block data is written through the AHB address of
* the block, as the indirect write sequence requires, under the RRAM PC lock.
*
* \param base
* RRAM controller.
*
* \param addr
* Block address, 16-byte aligned, non-secure or secure alias.
*
* \param data
* The four 32-bit words to write.
*
* \return
* CY_RRAM_SUCCESS, CY_RRAM_BAD_PARAM, CY_RRAM_ACQUIRE_PC_LOCK_FAIL or
* CY_RRAM_OPERATION_TIME_OUT_ERROR. CY_RRAM_SUCCESS means that the controller
* finished the operation, not that the data is programmed: the programming
* result (NVM_STATUS.VERR) is not an error for an overwrite, because OTP bits
* cannot be cleared, and NVM_HRESP does not report the result of an indirect
* write. Read the block back to check it.
*
*******************************************************************************/
cy_en_rram_status_t STL_RRAM_Backend_OtpOverwriteBlock(RRAMC_Type* base, uint32_t addr, const uint32_t* data);

/** \endcond */

#endif /* defined(CY_IP_MXS22RRAMC) && (CY_IP_MXS22RRAMC_VERSION == 1u) */

#endif /* SELFTEST_RRAM_ECC_BACKEND_H */
