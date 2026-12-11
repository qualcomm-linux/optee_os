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

# When enabled, CFG_QCOM_TME_INTF enables the TME interface: the
# functions that can communicate with TME. The messages are sent to TME
# through TF-A, so it needs CFG_QCOM_EL3_LSP_COMM. It is off by default
# as it also needs CFG_CORE_EL3_SPMC.
CFG_QCOM_TME_INTF ?= n
ifeq ($(CFG_QCOM_TME_INTF),y)
$(call force,CFG_QCBOR,y)
$(call force,CFG_QCOM_EL3_LSP_COMM,y)
# Image anti-rollback is tracked by TME for the images that have no fuse
# bank
CFG_QCOM_PAS_ARB_TME ?= y
# The PIL images share ANTIROLLBACK_ROW9 with another image's counter, see
# secboot/cacao/secboot_img_arb_table.h. Keep the separate fuse bank off
# until the image ARB reader masks the row to the PIL counter bits.
CFG_QCOM_PAS_ARB_SEP_BANK ?= n
else
# There is no QFPROM driver here, so without TME there is nowhere to keep
# the image anti-rollback versions
CFG_QCOM_PAS_ARB ?= n
endif
