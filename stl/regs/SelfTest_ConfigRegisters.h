/*******************************************************************************
* File Name: SelfTest_ConfigRegisters.h
*
* Description:
*  This file provides function prototypes, constants, and parameter values used
*  for the Startup Configuration Register self tests.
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
 * \defgroup group_regs Startup Register (Startup Register STL module)
 * \{
 *
 * This test describes and shows an example of how to check the startup configuration registers:
 * <br>
 * 1) Test digital clock configuration registers <br>
 * 2) Test analog configuration registers (set to default values after startup) <br>
 * 3) Test the GPIO configuration and HSIOM registers <br>
 *
 * \section group_regs_more_information More Information
 *
 * Two test modes are implemented in the functions:
 *
 *      1) Store duplicates of startup configuration registers in nonvolatile storage after the device startup.
 *         Periodically, the configuration registers are compared with the stored duplicates. Corrupted
 *         registers can be restored from nonvolatile storage after checking.
 *      2) Compare the calculated CRC with the CRC previously stored in nonvolatile storage if the CRC status
 *         semaphore is set. If the status semaphore is not set, the CRC must be calculated and
 *         stored in nonvolatile storage, and the status semaphore must be set.
 *
 *
 * \defgroup group_regs_macros Macros
 * \defgroup group_regs_functions Functions
 */

#if !defined(SELFTEST_CONFIGREGISTERS_H)
    #define SELFTEST_CONFIGREGISTERS_H
#include "cy_pdl.h"
#include "SelfTest_common.h"
#include "cycfg.h"
#include <string.h>

/***************************************
* Initial Parameter Constants
***************************************/
/** \addtogroup group_regs_macros
 * \{
 */

/* Supports two self test modes: */
/** Stores duplicates of registers to nonvolatile storage and compares duplicates with registers. Registers can be
 *  restored in this mode. */
#define CFG_REGS_TO_FLASH_MODE           (1u)
/** Calculates the registers CRC and stores to nonvolatile storage; recalculates CRC and compares with the saved CRC. */
#define CFG_REGS_CRC_MODE                (0u)

/** Select which mode to use (CFG_REGS_TO_FLASH_MODE or CFG_REGS_CRC_MODE) */
#if !defined(STARTUP_CFG_REGS_MODE)
    #define STARTUP_CFG_REGS_MODE        CFG_REGS_TO_FLASH_MODE
#endif

#if defined(SELFTEST_PSE8X_FAMILY) && defined(CY_IP_MXS22RRAMC)
    #define SELFTEST_CFG_REGS_RRAM_BACKEND    (1u)
#endif

#if defined(SELFTEST_CFG_REGS_RRAM_BACKEND) || defined(CY_DOXYGEN)
/* Base of the RRAM region used to store/verify the register copies or CRC record.
 *  Prefer the generated core-agnostic CYMEM_stl_startup_regs_nvm_* aliases when
 *  they are visible for the active core. CM55 exports only the C-bus alias, so
 *  fall back to CYMEM_stl_startup_regs_nvm_C_START when START is not available.
 *  If the dedicated STL region is not configured, use the end of the generated
 *  user_nvm region. Override CONF_REG_RRAM_NVM_ADDR_BASE / _SIZE when the
 *  application provides another suitable RRAM region. If no region is configured,
 *  the RRAM-backed functions return an error when called. */
    #ifndef CONF_REG_RRAM_NVM_ADDR_BASE
        #if defined(CYMEM_stl_startup_regs_nvm_START)
            #define CONF_REG_RRAM_NVM_ADDR_BASE    CYMEM_stl_startup_regs_nvm_START
        #elif defined(CYMEM_stl_startup_regs_nvm_C_START)
            #define CONF_REG_RRAM_NVM_ADDR_BASE    CYMEM_stl_startup_regs_nvm_C_START
        #elif defined(CYMEM_CM33_0_stl_startup_regs_nvm_START)
            #define CONF_REG_RRAM_NVM_ADDR_BASE    CYMEM_CM33_0_stl_startup_regs_nvm_START
        #elif defined(CYMEM_CM33_0_S_stl_startup_regs_nvm_START)
            #define CONF_REG_RRAM_NVM_ADDR_BASE    CYMEM_CM33_0_S_stl_startup_regs_nvm_START
        #elif defined(CYMEM_CM55_0_stl_startup_regs_nvm_C_START)
            #define CONF_REG_RRAM_NVM_ADDR_BASE    CYMEM_CM55_0_stl_startup_regs_nvm_C_START
        #elif defined(CYMEM_user_nvm_START)
            #define CONF_REG_RRAM_NVM_ADDR_BASE    CYMEM_user_nvm_START
        #elif defined(CYMEM_user_nvm_C_START)
            #define CONF_REG_RRAM_NVM_ADDR_BASE    CYMEM_user_nvm_C_START
        #elif defined(CYMEM_CM33_0_user_nvm_START)
            #define CONF_REG_RRAM_NVM_ADDR_BASE    CYMEM_CM33_0_user_nvm_START
        #elif defined(CYMEM_CM33_0_user_nvm_C_START)
            #define CONF_REG_RRAM_NVM_ADDR_BASE    CYMEM_CM33_0_user_nvm_C_START
        #elif defined(CYMEM_CM33_0_S_user_nvm_START)
            #define CONF_REG_RRAM_NVM_ADDR_BASE    CYMEM_CM33_0_S_user_nvm_START
        #elif defined(CYMEM_CM33_0_S_user_nvm_C_START)
            #define CONF_REG_RRAM_NVM_ADDR_BASE    CYMEM_CM33_0_S_user_nvm_C_START
        #elif defined(CYMEM_CM55_0_user_nvm_C_START)
            #define CONF_REG_RRAM_NVM_ADDR_BASE    CYMEM_CM55_0_user_nvm_C_START
        #elif defined(CY_DOXYGEN)
/** User-overridable base address of the RRAM region used for PSOC Edge E84 devices startup
 *  configuration register persistence. When this macro is not defined by the
 *  application, the generated stl_startup_regs_nvm region is selected if it is
 *  available; otherwise, the generated user_nvm region is used. The register
 *  copies or CRC record are stored at the end of the selected region.
 *
 * \note
 * Applicable only for PSOC Edge E84 devices.
 */
            #define CONF_REG_RRAM_NVM_ADDR_BASE    (0u)
        #endif /* if defined(CYMEM_stl_startup_regs_nvm_START) */
    #endif /* ifndef CONF_REG_RRAM_NVM_ADDR_BASE */
    #ifndef CONF_REG_RRAM_NVM_SIZE
        #if defined(CYMEM_stl_startup_regs_nvm_SIZE)
            #define CONF_REG_RRAM_NVM_SIZE         CYMEM_stl_startup_regs_nvm_SIZE
        #elif defined(CYMEM_CM33_0_stl_startup_regs_nvm_SIZE)
            #define CONF_REG_RRAM_NVM_SIZE         CYMEM_CM33_0_stl_startup_regs_nvm_SIZE
        #elif defined(CYMEM_CM33_0_S_stl_startup_regs_nvm_SIZE)
            #define CONF_REG_RRAM_NVM_SIZE         CYMEM_CM33_0_S_stl_startup_regs_nvm_SIZE
        #elif defined(CYMEM_CM55_0_stl_startup_regs_nvm_SIZE)
            #define CONF_REG_RRAM_NVM_SIZE         CYMEM_CM55_0_stl_startup_regs_nvm_SIZE
        #elif defined(CYMEM_user_nvm_SIZE)
            #define CONF_REG_RRAM_NVM_SIZE         CYMEM_user_nvm_SIZE
        #elif defined(CYMEM_CM33_0_user_nvm_SIZE)
            #define CONF_REG_RRAM_NVM_SIZE         CYMEM_CM33_0_user_nvm_SIZE
        #elif defined(CYMEM_CM33_0_S_user_nvm_SIZE)
            #define CONF_REG_RRAM_NVM_SIZE         CYMEM_CM33_0_S_user_nvm_SIZE
        #elif defined(CYMEM_CM55_0_user_nvm_SIZE)
            #define CONF_REG_RRAM_NVM_SIZE         CYMEM_CM55_0_user_nvm_SIZE
        #elif defined(CY_DOXYGEN)
/** User-overridable size, in bytes, of the RRAM region used for PSOC Edge E84 devices startup
 *  configuration register persistence. When this macro is not defined by the
 *  application, the size is selected from the generated stl_startup_regs_nvm or
 *  user_nvm region.
 *
 * \note
 * Applicable only for PSOC Edge E84 devices.
 */
            #define CONF_REG_RRAM_NVM_SIZE         (0u)
        #endif /* if defined(CYMEM_stl_startup_regs_nvm_SIZE) */
    #endif /* ifndef CONF_REG_RRAM_NVM_SIZE */

/** \cond INTERNAL */
    #if defined(CONF_REG_RRAM_NVM_ADDR_BASE) && defined(CONF_REG_RRAM_NVM_SIZE)
        #define SELFTEST_CFG_REGS_RRAM_STORAGE_CONFIGURED    (1u)
    #endif
/** \endcond */
#endif /* if defined(SELFTEST_CFG_REGS_RRAM_BACKEND) || defined(CY_DOXYGEN) */

#if (STARTUP_CFG_REGS_MODE == CFG_REGS_CRC_MODE)

/** The first byte to store before storing CRC. */
    #define CRC_STARTUP_SEMAPHORE        (0x5Au)

/** The number of bytes from the end of nonvolatile storage. */
    #define CRC_STARTUP_SEMAPHORE_SHIFT  (13u)

/** The number of bytes from the end of nonvolatile storage. */
    #define CRC_STARTUP_LO               (12u)


/* Define the nonvolatile storage used to keep the startup register CRC record. */
#if defined(SELFTEST_CFG_REGS_RRAM_BACKEND)
    #if defined(SELFTEST_CFG_REGS_RRAM_STORAGE_CONFIGURED)
/** The number of RRAM bytes to store the CRC record. */
        #define CONF_REG_RRAM_CRC_STORAGE_SIZE_BYTES   CY_RRAM_BLOCK_SIZE_BYTES
/** The start address of the RRAM block used to store the CRC record. */
        #define CONF_REG_RRAM_CRC_STORAGE_ADDR         \
        (CONF_REG_RRAM_NVM_ADDR_BASE + CONF_REG_RRAM_NVM_SIZE - CONF_REG_RRAM_CRC_STORAGE_SIZE_BYTES)
/** The byte offset for the CRC status semaphore inside the RRAM CRC block. */
        #define CONF_REG_RRAM_CRC_SEMAPHORE_OFFSET     \
        (CONF_REG_RRAM_CRC_STORAGE_SIZE_BYTES - CRC_STARTUP_SEMAPHORE_SHIFT)
/** The byte offset for the stored CRC inside the RRAM CRC block. */
        #define CONF_REG_RRAM_CRC_LO_OFFSET            \
        (CONF_REG_RRAM_CRC_STORAGE_SIZE_BYTES - CRC_STARTUP_LO)
    #endif /* if defined(SELFTEST_CFG_REGS_RRAM_STORAGE_CONFIGURED) */
#elif defined(SELFTEST_PSOC4_FAMILY) || defined(SELFTEST_PSOC6_FAMILY) || defined(SELFTEST_PSC3_FAMILY)
/** Calculates the offset address for the last row of Flash for storing the register data.*/
    #define LAST_ROW_IN_FLASH_OFFSET        ((CY_FLASH_SIZE - CY_FLASH_SIZEOF_ROW))
/** Calculates the starting address of the last row. This value may differ depending on the device used. */
    #define LAST_ROW_IN_FLASH_ADDR          (CY_FLASH_BASE + (LAST_ROW_IN_FLASH_OFFSET))
#elif defined(SELFTEST_XMC7X_FAMILY) || defined(SELFTEST_XMC5X_FAMILY)
/** The base address of Code Flash for XMC7000 and XMC5000 device families. */
    #define CONF_REG_FLASH_SMALL_SECTOR_ADDR_BASE      CY_FLASH_SM_SBM_BASE
/** The size of Code Flash for XMC7000 and XMC5000 device families. */
    #define CONF_REG_FLASH_SMALL_SECTOR_SIZE           CY_FLASH_SM_SBM_SIZE
/** Calculates the offset address for the last row of Flash for storing the register data.*/
    #define LAST_ROW_IN_FLASH_OFFSET        \
    ((CONF_REG_FLASH_SMALL_SECTOR_SIZE - CY_FLASH_SIZEOF_ROW))
/** Calculates the starting address of the last row. This value may differ depending on the device used. */
    #define LAST_ROW_IN_FLASH_ADDR          \
    (CONF_REG_FLASH_SMALL_SECTOR_ADDR_BASE + (LAST_ROW_IN_FLASH_OFFSET))
#endif /* defined(SELFTEST_PSOC4_FAMILY) || defined(SELFTEST_PSOC6_FAMILY) */
#else /* if (STARTUP_CFG_REGS_MODE == CFG_REGS_TO_FLASH_MODE) */


#if defined(SELFTEST_XMC7X_FAMILY)
/** Base address of Code Flash only for the XMC7000 Family. */
    #define CONF_REG_FLASH_SMALL_SECTOR_ADDR_BASE      CY_FLASH_SM_SBM_BASE
/** The size of Code Flash only for the XMC7000 Family. */
    #define CONF_REG_FLASH_SMALL_SECTOR_SIZE           CY_FLASH_SM_SBM_SIZE
/** The number of Flash rows to save the configuration registers. */
    #define CONF_REG_NUMBER_OF_ROWS     0x02u
/** The row number to store the config register. */
    #define CONF_REG_FIRST_ROW          \
    ((CONF_REG_FLASH_SMALL_SECTOR_SIZE / CY_FLASH_SIZEOF_ROW) - CONF_REG_NUMBER_OF_ROWS)
/** The start address of the row to store the config register. */
    #define CONF_REG_FIRST_ROW_ADDR     \
    (CONF_REG_FLASH_SMALL_SECTOR_ADDR_BASE + (CONF_REG_FIRST_ROW * CY_FLASH_SIZEOF_ROW))
#elif defined(SELFTEST_PSOC4_FAMILY) || defined(SELFTEST_PSOC6_FAMILY) || defined(SELFTEST_PSC3_FAMILY)
/** The number of Flash rows to save the configuration registers. */
    #define CONF_REG_NUMBER_OF_ROWS     0x01u
/** The row number to store the config register. */
    #define CONF_REG_FIRST_ROW          \
    ((CY_FLASH_SIZE / CY_FLASH_SIZEOF_ROW) - CONF_REG_NUMBER_OF_ROWS)
/** The start address of the row to store the config register. */
    #define CONF_REG_FIRST_ROW_ADDR     (CY_FLASH_BASE + (CONF_REG_FIRST_ROW * CY_FLASH_SIZEOF_ROW))
#elif defined(SELFTEST_XMC5X_FAMILY)
/** Base address of Code Flash for XMC5000. */
    #define CONF_REG_FLASH_SMALL_SECTOR_ADDR_BASE      CY_FLASH_SM_SBM_BASE
/** The size of Code Flash for XMC5000. */
    #define CONF_REG_FLASH_SMALL_SECTOR_SIZE           CY_FLASH_SM_SBM_SIZE
/** The number of Flash rows to save the configuration registers. */
    #define CONF_REG_NUMBER_OF_ROWS     0x02u
/** The row number to store the config register. */
    #define CONF_REG_FIRST_ROW          \
    ((CONF_REG_FLASH_SMALL_SECTOR_SIZE / CY_FLASH_SIZEOF_ROW) - CONF_REG_NUMBER_OF_ROWS)
/** The start address of the row to store the config register. */
    #define CONF_REG_FIRST_ROW_ADDR     \
    (CONF_REG_FLASH_SMALL_SECTOR_ADDR_BASE + (CONF_REG_FIRST_ROW * CY_FLASH_SIZEOF_ROW))
#endif /* defined(SELFTEST_XMC7X_FAMILY) */
#endif /* (STARTUP_CFG_REGS_MODE == CFG_REGS_CRC_MODE) */

#if defined(SELFTEST_XMC7X_FAMILY) || defined(SELFTEST_XMC5X_FAMILY)
/** The size of a small Code Flash sector, the smallest erasable unit: 8 KB per the XMC7000 and XMC5000 TRMs. */
    #define CONF_REG_FLASH_SECTOR_SIZE  (0x2000u)
/** The base address of the small sector that holds the stored startup configuration register data. */
    #define CONF_REG_FLASH_SECTOR_ADDR  \
    ((CONF_REG_FLASH_SMALL_SECTOR_ADDR_BASE + CONF_REG_FLASH_SMALL_SECTOR_SIZE) - CONF_REG_FLASH_SECTOR_SIZE)
#endif /* defined(SELFTEST_XMC7X_FAMILY) || defined(SELFTEST_XMC5X_FAMILY) */

/** \} group_regs_macros */

#if !defined(COMPONENT_PPCA_DEVICE) || defined(CY_DOXYGEN)

/***************************************
* Function Prototypes
***************************************/
/**
 * \addtogroup group_regs_functions
 * \{
 */

/*******************************************************************************
* Function Name: SelfTests_StartUp_ConfigReg
****************************************************************************//**
*
* This function call checks the configuration registers by comparing the value
* stored in nonvolatile storage with the current configuration registers value.
* If the values are different, the function returns a fail.
*
* \note
* In \ref CFG_REGS_TO_FLASH_MODE, call \ref SelfTests_Save_StartUp_ConfigReg
* once to create the stored baseline before using this check. In
* \ref CFG_REGS_CRC_MODE, the first successful call stores the CRC baseline and
* returns \ref CRC_SAVED_STATUS; subsequent calls perform the comparison.
*
* \note
* This API is not available on the PPCA CPU cores of PSOC Control C3 M8 devices.
*
* \return
*  \ref OK_STATUS (0) - Test passed in CFG_REGS_TO_FLASH_MODE. <br>
*  \ref ERROR_STATUS (1) - Test failed or nonvolatile storage access failed. <br>
*  \ref CRC_SAVED_STATUS (2) - CRC was stored successfully in CFG_REGS_CRC_MODE. <br>
*  \ref PASS_COMPLETE_STATUS (3) - CRC matched the stored CRC in CFG_REGS_CRC_MODE. <br>
*
*******************************************************************************/
uint8_t SelfTests_StartUp_ConfigReg(void);

#if defined(SELFTEST_PSOC6_FAMILY)

/*******************************************************************************
* Function Name: SelfTests_Init_StartUp_ConfigReg
****************************************************************************//**
*
* This function must be always called to initialize the AREF address depending on the device.
*
*
* \note
* Applicable only for PSOC6 devices
*
*
* \return
*  None
*
*******************************************************************************/
void SelfTests_Init_StartUp_ConfigReg(void);
#endif

/** \} group_regs_functions */


/**
 * \addtogroup group_regs_functions
 * \{
 */
#if (STARTUP_CFG_REGS_MODE == CFG_REGS_TO_FLASH_MODE)
#if defined(SELFTEST_CFG_REGS_RRAM_BACKEND) && !defined(CY_DOXYGEN)
cy_en_rram_status_t SelfTests_Save_StartUp_ConfigReg(void);
#else
/*******************************************************************************
* Function Name: SelfTests_Save_StartUp_ConfigReg
****************************************************************************//**
*
*
*  This function stores the configuration registers to nonvolatile storage.
*
* \note
*  The actual return type depends on the selected backend:
*  cy_en_rram_status_t applicable only on PSOC Edge E84 devices.
*  cy_en_flashdrv_status_t applicable for PSOC 4, PSOC 6, PSOC Control C3, XMC7000, and XMC5000 device families.
*
* \note
* Used only if STARTUP_CFG_REGS_MODE == CFG_REGS_TO_FLASH_MODE. <br>
* This function must be called once after the initial PSOC power up and initialization before
* entering the main program.
* Do not call it periodically or after runtime configuration changes that should
* be detected by the startup-register self-test, because it overwrites the
* nonvolatile baseline used by \ref SelfTests_StartUp_ConfigReg.
*
* \note
* This API is not available on the PPCA CPU cores of PSOC Control C3 M8 devices.
*
* \return
*  RRAM backend: CY_RRAM_SUCCESS - Writing to RRAM is successful. <br>
*  RRAM backend: Other cy_en_rram_status_t values - Writing to RRAM is not successful. Refer to
*  the RRAM Driver PDL documentation for error codes. <br>
*  Flash backend: CY_FLASH_DRV_SUCCESS - Writing to Flash is successful. <br>
*  Flash backend: Other cy_en_flashdrv_status_t values - Writing to Flash is not successful. Refer
*  to the Flash Driver PDL documentation for error codes.
*
*
*******************************************************************************/
cy_en_flashdrv_status_t SelfTests_Save_StartUp_ConfigReg(void);
#endif /* defined(SELFTEST_CFG_REGS_RRAM_BACKEND) && !defined(CY_DOXYGEN) */
#endif /* (STARTUP_CFG_REGS_MODE == CFG_REGS_TO_FLASH_MODE) */
/** \} group_regs_functions */

#endif /* !defined(COMPONENT_PPCA_DEVICE) || defined(CY_DOXYGEN) */

/** \} group_regs */

#endif /* SELFTEST_CONFIGREGISTERS_H */

/* [] END OF FILE */
