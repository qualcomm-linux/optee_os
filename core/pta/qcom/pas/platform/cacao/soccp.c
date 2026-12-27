// SPDX-License-Identifier: BSD-2-Clause
/*
 * Copyright (c) 2026, Qualcomm Technologies, Inc. and/or its subsidiaries.
 */

#include <io.h>
#include <mm/core_memprot.h>
#include <mm/core_mmu.h>
#include <platform_config.h>
#include <pta_qcom_pas.h>
#include <resource_table.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <util.h>

#include "pas_subsys.h"
#include "soccp.h"

#define SOCCP_STRIDE			0x4

#define MAX_NONCACHE_REMAPPER		4
#define MAX_NONCACHE_SID		5
#define MAX_CACHE_REMAPPER		2
#define MAX_CACHE_SID			2

#define SOCCP_SID_ID(n)			((n) & 0xf)
#define SOCCP_SID_DEVICE		BIT(8)
#define SOCCP_SID_SEC			BIT(16)

#define SOCCP_REMAPPER_ENABLE		BIT(0)
#define SOCCP_REMAPPER_PAGE(n)		(((n) & 0x1f) << 27)

/* One SID slot: NONCACHE_SIDn / CACHE_SIDn (n = index) written with @val. */
struct soccp_sid {
	uint32_t index;
	uint32_t val;
};

/* Offsets are relative to SOCCP_CSR_BASE; values from the redbud SOCCP HSR. */
struct soccp_regs {
	uint32_t noncache_sid_remapper;
	uint32_t cache_sid_remapper;
	uint32_t noncache_sid;
	uint32_t cache_sid;
	uint32_t num_noncache_remapper;
	uint32_t num_noncache_sid;
	uint32_t num_cache_remapper;
	uint32_t num_cache_sid;
	uint32_t noncache_remapper_val[MAX_NONCACHE_REMAPPER];
	struct soccp_sid noncache_sid_val[MAX_NONCACHE_SID];
	uint32_t cache_remapper_val[MAX_CACHE_REMAPPER];
	struct soccp_sid cache_sid_val[MAX_CACHE_SID];
	uint32_t reset_vector;
	uint32_t reset_vector_val;
	uint32_t spare_reg0;
};

static const struct soccp_regs soccp_regs = {
	.noncache_sid_remapper = 0x62080,
	.cache_sid_remapper = 0x62280,
	.noncache_sid = 0x62000,
	.cache_sid = 0x62200,
	.num_noncache_remapper = MAX_NONCACHE_REMAPPER,
	.num_noncache_sid = MAX_NONCACHE_SID,
	.num_cache_remapper = MAX_CACHE_REMAPPER,
	.num_cache_sid = MAX_CACHE_SID,
	.noncache_remapper_val = {
		SOCCP_REMAPPER_PAGE(0) | SOCCP_REMAPPER_ENABLE,
		SOCCP_REMAPPER_PAGE(1) | SOCCP_REMAPPER_ENABLE,
		SOCCP_REMAPPER_PAGE(2) | SOCCP_REMAPPER_ENABLE,
		SOCCP_REMAPPER_PAGE(3) | SOCCP_REMAPPER_ENABLE,
	},
	/* SID0..3 = 4 (MMIO), SID8 = 0 (SMEM/Global Sync); others left at POR. */
	.noncache_sid_val = {
		{ .index = 0, .val = SOCCP_SID_ID(4) },
		{ .index = 1, .val = SOCCP_SID_ID(4) },
		{ .index = 2, .val = SOCCP_SID_ID(4) },
		{ .index = 3, .val = SOCCP_SID_ID(4) },
		{ .index = 8, .val = SOCCP_SID_ID(0) },
	},
	.cache_remapper_val = {
		SOCCP_REMAPPER_PAGE(16) | SOCCP_REMAPPER_ENABLE,
		SOCCP_REMAPPER_PAGE(17) | SOCCP_REMAPPER_ENABLE,
	},
	.cache_sid_val = {
		{ .index = 0, .val = SOCCP_SID_ID(0) },
		{ .index = 1, .val = SOCCP_SID_ID(0) },
	},
	.reset_vector = 0x3000c,
	.reset_vector_val = 0x81fc6000,
	.spare_reg0 = 0x60048,
};

/* Remappers program the memory map, so no host devmem table is exposed. */
static const struct fw_rsc_devmem soccp_mem_res[] = {
};

DEFINE_RESOURCE_TABLE(SOCCP, ARRAY_SIZE(soccp_mem_res));

static struct qcom_pas_data *soccp_dtb_data(uint32_t pas_id)
{
	struct qcom_pas_subsys *subsystems = NULL;
	size_t count = 0;
	size_t i;

	subsystems = qcom_pas_platform_subsys(&count);
	for (i = 0; i < count; i++)
		if (subsystems[i].data.pas_id == pas_id)
			return &subsystems[i].data;

	return NULL;
}

static TEE_Result soccp_fw_start(struct qcom_pas_data *data)
{
	vaddr_t base = io_pa_or_va(&data->base, data->size);
	struct qcom_pas_data *dtb = soccp_dtb_data(DTB_ID_SOCCP);
	const struct soccp_regs *r = &soccp_regs;
	unsigned int i;

	if (!base)
		return TEE_ERROR_NO_DATA;

	for (i = 0; i < r->num_noncache_sid; i++)
		io_write32(base + r->noncache_sid +
			   r->noncache_sid_val[i].index * SOCCP_STRIDE,
			   r->noncache_sid_val[i].val);

	for (i = 0; i < r->num_noncache_remapper; i++)
		io_write32(base + r->noncache_sid_remapper + i * SOCCP_STRIDE,
			   r->noncache_remapper_val[i]);

	for (i = 0; i < r->num_cache_sid; i++)
		io_write32(base + r->cache_sid +
			   r->cache_sid_val[i].index * SOCCP_STRIDE,
			   r->cache_sid_val[i].val);

	for (i = 0; i < r->num_cache_remapper; i++)
		io_write32(base + r->cache_sid_remapper + i * SOCCP_STRIDE,
			   r->cache_remapper_val[i]);

	io_write32(base + r->reset_vector, r->reset_vector_val);

	/* Publish the DTB base to the firmware only if a DTB companion loaded. */
	if (dtb && dtb->fw_base)
		io_write32(base + r->spare_reg0, (uint32_t)dtb->fw_base);

	return TEE_SUCCESS;
}

static TEE_Result soccp_fw_shutdown(struct qcom_pas_data *data)
{
	return qcom_clock_pas_reset(data->clk_group);
}

static TEE_Result soccp_dtb_fw_start(struct qcom_pas_data *data __unused)
{
	return TEE_SUCCESS;
}

static TEE_Result soccp_get_resource_table(struct resource_table *rt,
					   size_t *rt_size)
{
	const struct fw_rsc_hdr header = {
		.type = RSC_DEVMEM,
	};
	static struct resource_table table = {
		.ver = 1,
		.num = SOCCP_NUM_MEM_RESOURCES,
	};

	return get_mem_rsc(rt, rt_size, &table, &header, soccp_mem_res,
			   SOCCP_RESOURCE_TABLE_HEADER_SIZE,
			   SOCCP_RESOURCE_TABLE_SIZE);
}

const struct qcom_pas_ops soccp_ops = {
	.fw_start = soccp_fw_start,
	.fw_shutdown = soccp_fw_shutdown,
	.get_resource_table = soccp_get_resource_table,
};

const struct qcom_pas_ops soccp_dtb_ops = {
	.fw_start = soccp_dtb_fw_start,
};