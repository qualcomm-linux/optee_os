/* SPDX-License-Identifier: BSD-2-Clause */
/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 */

#ifndef TARGET_CONFIG_H
#define TARGET_CONFIG_H

#define TCSR_BOOT_MISC_DETECT	UL(0x1FD9000)

#define IMEM_BASE				UL(0x14680000)
#define IMEM_SIZE				UL(0x27000)
#define IMEM_DIAG_OFFSET		UL(0x720)
#define DIAG_SIZE			UL(0x3000)
#define DIAG_BASE			(IMEM_BASE + IMEM_SIZE - DIAG_SIZE)
#define DIAG_LOG_START_INFO		(IMEM_BASE + IMEM_DIAG_OFFSET)

#define GICD_BASE				UL(0x17200000)
#define GICR_BASE				UL(0x17260000)


#define AOP_CMD_DB_BASE                 UL(0x80EB4000)
#define AOP_CMD_DB_SIZE                 UL(0x2000)

#define MSG_RAM_SECTION_SIZE            UL(0x00010000)

#define RPMH_BASE_ADDR                  UL(0x17A00000)
#define RPMH_RSC_SIZE                   UL(0x40000)

#define GCC_BASE			UL(0x00100000)
#define GCC_SIZE			UL(0x001f0000)

#define DRAM0_BASE			UL(0x80000000)
#define DRAM0_SIZE			UL(0x10000000)

#define DRAM1_BASE			ULL(0x880000000)
#define DRAM1_SIZE			ULL(0x780000000)

#define GENI_UART_REG_BASE		UL(0xa94000)
#define QCOM_RNG_REG_BASE		UL(0x010c1000)

#define AOP_MSG_RAM_BASE         UL(0x0C300000)
#define AOP_MSG_RAM_SIZE         UL(0x00100000)

#define AOSS_BASE				UL(0x0b000000)
#define AOSS_SIZE				UL(0x04000000)

#define TCSR_BASE				UL(0x01f00000)
#define TCSR_SIZE				UL(0x00100000)

#define LPASS_BASE				UL(0x33000000)
#define LPASS_SIZE				UL(0x03c00000)

#define TLMM_BASE					UL(0x0f000000)
#define TLMM_BASE_SIZE				UL(0x01000000)

/* SMEM base address */
#define SMEM_BASE               0x81416000
#define SMEM_SIZE               0x00200000

/*
 * Software-readable fuse range holding the secure-boot, OEM and device
 * identifier fuses.
 */
#define SECURITY_CONTROL_BASE		UL(0x221c8000)
#define SECURITY_CONTROL_SIZE		UL(0x00001000)

#ifdef CFG_QCOM_QFPROM_FUSEPROV
/*
 * The window holding the fuse provisioning data is not known for this
 * target. Define CFG_SEC_ELF_DDR_ADDR and CFG_SEC_ELF_DDR_SIZE from the
 * producer of the data before enabling the feature. The window must be
 * secure memory that is authenticated before this image runs, and then
 * PROVISION_WINDOW_MEM_AREA must be MEM_AREA_RAM_SEC and
 * PROVISION_WINDOW_SECURE must be defined, as on Nord:
 *
 * #define CFG_SEC_ELF_DDR_ADDR		UL(...)
 * #define CFG_SEC_ELF_DDR_SIZE		UL(...)
 * #define PROVISION_WINDOW_MEM_AREA	MEM_AREA_RAM_SEC
 * #define PROVISION_WINDOW_SECURE
 *
 * Also still to be provided, their values are not known. Without them the
 * corresponding check is not done:
 * - PROVISION_WRITE_PERM_ADDR and PROVISION_WRITE_PERM_MASK, to refuse
 *   programming once the write permission fuses are set
 * - PROVISION_READ_PERM_ADDR and PROVISION_WRITE_PERM_ADDR, the rows holding
 *   the read and write disable fuses of the regions
 * - PROVISION_V3_PERM_MASKS, the bits of those rows that guard each region,
 *   as { SECDAT_V3_REGION_xxx, mask } pairs. A region listed there is only
 *   read and programmed while neither of its fuses is disabled, it is
 *   skipped when both are, and programming fails when only one is.
 */
#ifndef CFG_SEC_ELF_DDR_ADDR
#error "CFG_QCOM_QFPROM_FUSEPROV=y needs the provisioning window, see above"
#endif
#endif /* CFG_QCOM_QFPROM_FUSEPROV */

#endif /* TARGET_CONFIG_H */
