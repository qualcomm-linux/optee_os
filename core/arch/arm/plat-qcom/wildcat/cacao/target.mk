# SPDX-License-Identifier: BSD-2-Clause
# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.

# Qualcomm Cacao platform configuration.

$(call force,CFG_TEE_CORE_NB_CORE,3)

# DARE-TZ secure memory regions. DARE is an in-line memory encryption
# IP on Wildcat; it is set up by the TME root-of-trust before OP-TEE
# runs, so no specific OP-TEE driver is needed.
CFG_TZDRAM_START ?= 0x80FCF000
CFG_TEE_RAM_VA_SIZE ?= 0x145000
CFG_TA_RAM_VA_SIZE ?= 0x300000

CFG_DRIVERS_CLK ?= y
CFG_DRIVERS_QCOM_CLK ?= y

# QUPv3 serial-engine (bus) clock set-rate/DFS walker, consumed on-demand by a
# future TEE-side SPI/I2C driver. Set-rate votes CX/MX via RPMh, so pull
# cmd_db/RPMh client in whenever the walker is built.
CFG_QCOM_CLK_CFG ?= y
ifeq ($(CFG_QCOM_CLK_CFG),y)
$(call force,CFG_QCOM_CMD_DB,y)
$(call force,CFG_QCOM_RPMH_CLIENT,y)
endif
CFG_QCOM_PAS_PTA ?= y

# ICB (base/RPMh variant) depends on both RPMH_CLIENT and CMD_DB.
ifeq ($(CFG_QCOM_RPMH_CLIENT),y)
CFG_QCOM_ICB ?= y
endif

ifeq ($(CFG_QCOM_ICB),y)
# u_data.c defines 27 routes.
CFG_QCOM_ICB_MAX_CLIENTS = 27
endif

CFG_QCOM_CMD_DB ?= y
CFG_QCOM_RPMH_CLIENT ?= y
CFG_QCOM_TLMM ?= y

# Enabling SMEM Support
CFG_QCOM_SMEM ?= y

CFG_QCOM_QUPV3_FW_LOAD ?= y

CFG_QCOM_CHIPINFO ?= y
CFG_QCOM_PLATFORMINFO ?= y

ifeq ($(CFG_QCOM_PAS_PTA),y)
CFG_QCOM_PAS_AUTH ?= y
ifeq ($(CFG_QCOM_PAS_AUTH),y)
$(call force,CFG_QCOM_FUSE_PTA,y)
endif
CFG_PAS_MD_SLOTS = 16
CFG_RESERVED_VASPACE_SIZE ?= (256 * 1024 * 1024)
CFG_IN_TREE_EARLY_TAS += qcom_pas/cff7d191-7ca0-4784-af13-48223b9a4fbe
endif

CFG_QCOM_DIAG_LOG ?= y

CFG_CORE_EL3_SPMC ?= y

# When enabled, CFG_QCOM_TME_INTF enables the TME interface: the
# functions that can communicate with TME. The messages are sent to TME
# through TF-A, so it needs CFG_QCOM_EL3_LSP_COMM.
CFG_QCOM_TME_INTF ?= y
ifeq ($(CFG_QCOM_TME_INTF),y)
$(call force,CFG_QCBOR,y)
$(call force,CFG_QCOM_EL3_LSP_COMM,y)
endif

$(call force,CFG_QCOM_CSRNG,y)
CFG_WITH_SOFTWARE_PRNG ?= n

# Fuse provisioning through the security processor, using the flat data
# format. It needs CFG_CORE_EL3_SPMC=y. The data window must be secure memory
# that is authenticated before OP-TEE runs, see target_config.h.
# CFG_QCOM_TME_ARB commits the anti-rollback state, which cannot be undone.
CFG_QCOM_QFPROM_FUSEPROV ?= y
ifeq ($(CFG_QCOM_QFPROM_FUSEPROV),y)
CFG_QCOM_PROVISION_BACKEND ?= tme
CFG_QCOM_PROVISION_SEC_ELF_V3 ?= y
CFG_QCOM_PROVISION_BUFFER_AUTHENTICATED ?= y
CFG_QCOM_TME_ARB ?= y
endif
