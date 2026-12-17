/*******************************************************************************
* File Name: SelfTest_ErrorInjection.h
*
* Description:
*  This file provides defines to force artificial errors and to
*  provoke detection of defects by self tests.
*
* Note:
*  After changing a define used by an assembly test (core register tests,
*  SRAM March stack-free), clean the project and rebuild it. A build may not
*  rebuild assembly files when a header changes, so the change would not get
*  into the build.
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

#if !defined(SELFTESTERRORINJECTION_H)
    #define SELFTESTERRORINJECTION_H

/* Every flag can be overridden from the command line (e.g. -DERROR_IN_FLASH=1)
* to build a fault-injected STL; the defaults below keep injection disabled. */
#if !defined(ERROR_IN_ADC)
    #define ERROR_IN_ADC                                    0u
#endif
#if !defined(ERROR_IN_OPAMP)
    #define ERROR_IN_OPAMP                                  0u
#endif
#if !defined(ERROR_IN_COMPARATOR)
    #define ERROR_IN_COMPARATOR                             0u
#endif
#if !defined(ERROR_IN_PTCOMPARATOR)
    #define ERROR_IN_PTCOMPARATOR                           0u
#endif
#if !defined(ERROR_IN_CLOCK)
    #define ERROR_IN_CLOCK                                  0u
#endif
#if !defined(ERROR_IN_PROGRAM_COUNTER)
    #define ERROR_IN_PROGRAM_COUNTER                        0u
#endif
/* CONTROL read-back is corrupted: the test returns ERROR_STATUS, CONTROL and stacks are restored */
#if !defined(ERROR_IN_CONTROL_REGISTER)
    #define ERROR_IN_CONTROL_REGISTER                       0u
#endif
/* CONTROL restore check is corrupted: the test never returns, stays in a safe-state loop (needs WDT) */
#if !defined(ERROR_IN_CONTROL_RESTORE)
    #define ERROR_IN_CONTROL_RESTORE                        0u
#endif
#if !defined(ERROR_IN_APSR_REGISTER)
    #define ERROR_IN_APSR_REGISTER                          0u
#endif
/* PRIMASK PM is forced to 1 after the PM = 0 write: the test returns ERROR_STATUS, PRIMASK is restored */
#if !defined(ERROR_IN_PRIMASK_REGISTER)
    #define ERROR_IN_PRIMASK_REGISTER                       0u
#endif
#if !defined(ERROR_IN_PROGRAM_FLOW)
    #define ERROR_IN_PROGRAM_FLOW                           0u
#endif
#if !defined(ERROR_IN_CPU_INSTRUCTIONS)
    #define ERROR_IN_CPU_INSTRUCTIONS                       0u
#endif
#if !defined(ERROR_IN_FLASH)
    #define ERROR_IN_FLASH                                  0u
#endif
#if !defined(ERROR_IN_RRAM)
    #define ERROR_IN_RRAM                                   0u
#endif
#if !defined(ERROR_IN_INTERRUPT_HANDLING)
    #define ERROR_IN_INTERRUPT_HANDLING                     0u
#endif
#if !defined(ERROR_IN_DIGITAL_IO)
    #define ERROR_IN_DIGITAL_IO                             0u
#endif
#if !defined(ERROR_IN_STACK_OVERFLOW)
    #define ERROR_IN_STACK_OVERFLOW                         0u
#endif
#if !defined(ERROR_IN_STACK_UNDERFLOW)
    #define ERROR_IN_STACK_UNDERFLOW                        0u
#endif
#if !defined(ERROR_IN_STARTUP_CONF_REG)
    #define ERROR_IN_STARTUP_CONF_REG                       0u
#endif
#if !defined(ERROR_IN_SPI_SCB)
    #define ERROR_IN_SPI_SCB                                0u
#endif
#if !defined(ERROR_IN_UART_SCB)
    #define ERROR_IN_UART_SCB                               0u
#endif
#if !defined(ERROR_IN_I2C_SCB)
    #define ERROR_IN_I2C_SCB                                0u
#endif
#if !defined(ERROR_IN_WDT)
    #define ERROR_IN_WDT                                    0u
#endif
#if !defined(ERROR_IN_PROTOCOL)
    #define ERROR_IN_PROTOCOL                               0u
#endif
#if !defined(ERROR_IN_IPC)
    #define ERROR_IN_IPC                                    0u
#endif
#if !defined(ERROR_IN_UART_DATA_XFER)
    #define ERROR_IN_UART_DATA_XFER                         0u
#endif
#if !defined(ERROR_IN_WWDT_LOWER_LIMIT)
    #define ERROR_IN_WWDT_LOWER_LIMIT                       0u
#endif
#if !defined(ERROR_IN_WWDT_INTR)
    #define ERROR_IN_WWDT_INTR                              0u
#endif
#if !defined(ERROR_IN_TIMER_COUNTER)
    #define ERROR_IN_TIMER_COUNTER                          0u
#endif
#if !defined(ERROR_IN_PWM)
    #define ERROR_IN_PWM                                    0u
#endif
#if !defined(ERROR_IN_CAN)
    #define ERROR_IN_CAN                                    0u
#endif
#if !defined(ERROR_IN_CANFD)
    #define ERROR_IN_CANFD                                  0u
#endif
#if !defined(ERROR_IN_PWM_GATEKILL)
    #define ERROR_IN_PWM_GATEKILL                           0u
#endif
#if !defined(ERROR_IN_DMA_DW)
    #define ERROR_IN_DMA_DW                                 0u
#endif
#if !defined(ERROR_IN_DMAC)
    #define ERROR_IN_DMAC                                   0u
#endif
#if !defined(ERROR_IN_HPDMA)
    #define ERROR_IN_HPDMA                                  0u
#endif
#if !defined(ERROR_IN_DAC)
    #define ERROR_IN_DAC                                    0u
#endif
#if !defined(ERROR_IN_SRAM_MARCH)
    #define ERROR_IN_SRAM_MARCH                             0u
#endif
#if !defined(ERROR_IN_SRAM_GALPAT)
    #define ERROR_IN_SRAM_GALPAT                            0u
#endif
#if !defined(ERROR_IN_SRAM_MARCH_STACKFREE)
    #define ERROR_IN_SRAM_MARCH_STACKFREE                   0u
#endif
#if !defined(ERROR_IN_MOTIF)
    #define ERROR_IN_MOTIF                                  0u
#endif
#if !defined(ERROR_IN_CORDIC)
    #define ERROR_IN_CORDIC                                 0u
#endif
#if !defined(ERROR_IN_EPU)
    #define ERROR_IN_EPU                                    0u
#endif
#if !defined(ERROR_IN_ECC)
    #define ERROR_IN_ECC                                    0u
#endif
#if !defined(ERROR_IN_ATOP_ADC)
    #define ERROR_IN_ATOP_ADC                               0u
#endif
#if !defined(ERROR_IN_HWFILT3P3Z)
    #define ERROR_IN_HWFILT3P3Z                             0u
#endif
#if !defined(ERROR_IN_ATOP_DAC)
    #define ERROR_IN_ATOP_DAC                               0u
#endif
#if !defined(ERROR_IN_ATOP_DCSG)
    #define ERROR_IN_ATOP_DCSG                              0u
#endif
#if !defined(ERROR_IN_ATOP_AFE)
    #define ERROR_IN_ATOP_AFE                               0u
#endif
#if !defined(ERROR_IN_ATOP_ADC_FILTER)
    #define ERROR_IN_ATOP_ADC_FILTER                        0u
#endif
#if !defined(ERROR_IN_CLB_SAFE_STATE)
    #define ERROR_IN_CLB_SAFE_STATE                         0u
#endif
#if !defined(ERROR_IN_CLB_INTR)
    #define ERROR_IN_CLB_INTR                               0u
#endif
#if !defined(ERROR_IN_CLB_DICO_PATH)
    #define ERROR_IN_CLB_DICO_PATH                          0u
#endif
#if !defined(ERROR_IN_CLB_DICO_IL)
    #define ERROR_IN_CLB_DICO_IL                            0u
#endif
#if !defined(ERROR_IN_CLB_DICO_LIMIT)
    #define ERROR_IN_CLB_DICO_LIMIT                         0u
#endif
#if !defined(ERROR_IN_CLB_MACO_SEQ)
    #define ERROR_IN_CLB_MACO_SEQ                           0u
#endif
#if !defined(ERROR_IN_CSV)
    #define ERROR_IN_CSV                                    0u
#endif

/* Flip a bit in DATA read-back to simulate register corruption */
#if !defined(ERROR_IN_IPC_PPCA_DATA)
    #define ERROR_IN_IPC_PPCA_DATA                          0u
#endif
/* Force PpcaWaitIsr() to always time out (ISR never fires) */
#if !defined(ERROR_IN_IPC_PPCA_NOTIFY)
    #define ERROR_IN_IPC_PPCA_NOTIFY                        0u
#endif
/* Fake a sticky INTR bit (falsify intrAfterClear) without skipping the real
 * clear */
#if !defined(ERROR_IN_IPC_PPCA_CLEAR)
    #define ERROR_IN_IPC_PPCA_CLEAR                         0u
#endif
/* Pretend ISR fired while interrupt was masked */
#if !defined(ERROR_IN_IPC_PPCA_MASK)
    #define ERROR_IN_IPC_PPCA_MASK                          0u
#endif
/* Erase the release-bit observation in the ISR context */
#if !defined(ERROR_IN_IPC_PPCA_RELEASE)
    #define ERROR_IN_IPC_PPCA_RELEASE                       0u
#endif
/* Simulate a spurious ISR firing on silent release */
#if !defined(ERROR_IN_IPC_PPCA_SILENT)
    #define ERROR_IN_IPC_PPCA_SILENT                        0u
#endif
#endif /* SELFTESTERRORINJECTION_H */
