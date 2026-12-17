# ModusToolbox™ Safety Test Library 3.8.0

Refer to the [README.md](./README.md) for a complete description of the ModusToolbox™ Safety Test Library.

## What is Included?

### PSOC™ Edge E84

* Compilers Supported: GCC_ARM, ARM, IAR, LLVM_ARM

* List of Self-Tests supported:
    | Group              | Module |
    | ------             | ------ |
    | System platform    | Interrupt, Clock, IPC, Startup Configuration Registers, DMA/DW, HPDMA, WDT |
    | CPU                | CPU Registers, CPU Instructions, Program Counter, Program Flow, FPU Registers, MVE Registers, APSR, CONTROL, PRIMASK |
    | Memory             | RAM (System SRAM, I-TCM, D-TCM, SoCMem), Stack, RRAM (Checksum, ECC), External memory CRC |
    | Peripheral         | Digital I/O, UART, I2C, SPI, CANFD, ADC, DAC, OP-AMP, Comparator, PTCOMP, Timer Counter, PWM, PWM Gatekill |

## What Changed?

### v3.8.0
* Added support for the PSOC™ Edge E84 device family.
* Added new tests for PSOC™ Edge devices: HPDMA, MVE registers, RRAM checksum, RRAM ECC monitoring and injection, OP-AMP buffer and PGA, ADC, DAC and PTCOMP on the Autonomous Analog block.
* Added the SelfTest_PWM_GateKill_Outputs() function that checks the PWM outputs after a kill on devices with TCPWM v2 or later.
* Added the SelfTest_I2C_Change_Slave_Address() function that selects the slave address used by the I2C test.
* Updated user documentation.
* Fixed build issues on PSOC™ Control C3 M7, P7 and P8 devices.
* Fixed build issues on the PPCA CPU cores of PSOC™ Control C3 M8 devices.
* Fixed SelfTest_I2C_SCB() to reset the master after a timeout and to detect master bus errors.
* Fixed UartMesMaster_DeInit() not stopping the guard timer.
* Updated SelfTests_ATOP_DAC() and SelfTests_ATOP_DCSG() to keep a running AREF and restore its configuration on PSOC™ Control C3 M8 devices.
* Added a settle time after the ADC trigger in the ATOP DCMP, ADC Filter and CLB tests on PSOC™ Control C3 M8 devices.

### v3.7.0
* Added new tests for XMC7000 devices: CSV, MPU, SMPU, PPU, eFuse, ADC_Config, CPU_Fast.
* Added new CPU tests for PSOC™ 4 devices: APSR, CONTROL and PRIMASK.
* Updated user documentation.
* Fixed issue with FLASH access in ECC and ConfigRegisters tests on XMC7000 devices.
* Fixed issue with missing settle time for ATOP DAC test on PSOC™ Control C3 M8 devices.

### v3.6.0
* Added support for the PSOC™ Control C3 M8 device family.
* Updated user documentation.
* Added support of runtime ECC self-tests for PSOC™ Control C3 devices.

### v3.5.0
* Added support for the PSOC™ Control C3 M6 device family.
* Updated user documentation.
* Fixed a failure in SelfTest_ECC() on XMC7000.

### v3.4.1
* Added new SelfTest_SRAM_March_Full and SelfTest_SRAM_March_Runtime tests.

### v3.4.0
* Updated user documentation.
* Added support of the XMC5000 device family.

### v3.3.1
* Fixed the return status for the SelfTest_UART_SCB() function for the case when the test is still in progress.
* Fixed build warnings for SAR ADC, ECC and IPC tests.

### v3.3.0
* Updated user documentation.
* Added support of the following device families:
    * PSOC™ 4000T
    * PSOC™ 4000S
    * PSOC™ 4100S
    * PSOC™ 4700S
* Added support of PSOC™ 4 devices for the following tests:
    * CAN
    * CANFD

### v3.2.0
* Updated user documentation.
* Added support for PSOC™ 4100T Plus and PSOC™ 4100S Plus device families.
* Added support of PSOC™ 4 devices for the following tests:
    * DMAC
    * Timer Counter
    * PWM
    * PWM Gatekill

---
(c) 2023-2026, Infineon Technologies AG, or an affiliate of Infineon
Technologies AG.  All rights reserved.
