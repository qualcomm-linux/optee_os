// SPDX-License-Identifier: BSD-2-Clause
/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 */

#include <drivers/qcom/cmd_db/cmd_db.h>
#include <drivers/qcom/qfprom/qfprom.h>
#include <drivers/qcom/rpmh/rpmh_client.h>
#include <initcall.h>
#include <inttypes.h>
#include <kernel/boot.h>
#include <kernel/panic.h>
#include <mm/core_memprot.h>
#include <mm/core_mmu.h>
#include <platform_config.h>
#include <stdlib.h>
#include <stdlib_ext.h>
#include <string.h>
#include <string_ext.h>
#include <trace.h>
#include <util.h>

#include "provision.h"
#include "provision_backend.h"
#ifdef CFG_QCOM_PROVISION_SEC_ELF_V3
#include "sec_elf_v3.h"
#else
#include "sec_elf_v2.h"
#endif

/* Memory type of the window holding the data, a platform may override it */
#ifndef PROVISION_WINDOW_MEM_AREA
#define PROVISION_WINDOW_MEM_AREA	MEM_AREA_RAM_NSEC
#endif

#ifdef CFG_QCOM_PROVISION_SEC_ELF_V3
#define PROVISION_BACKEND	provision_backend_tme
#define PROVISION_EXECUTE	provision_execute_v3
#else
#define PROVISION_BACKEND	provision_backend_qfprom
#define PROVISION_EXECUTE(be, data, len, blown) \
	provision_execute(data, len, blown)
#endif

register_phys_mem(PROVISION_WINDOW_MEM_AREA, CFG_SEC_ELF_DDR_ADDR,
		  CFG_SEC_ELF_DDR_SIZE);

#ifndef CFG_QCOM_PROVISION_SEC_ELF_V3
static TEE_Result discover_sec_elf(const uint8_t **data_out, size_t *size)
{
	const struct secdat_hdr *hdr = NULL;
	const uint8_t *data = NULL;

	if (!data_out || !size)
		return TEE_ERROR_BAD_PARAMETERS;

	data = phys_to_virt(CFG_SEC_ELF_DDR_ADDR, PROVISION_WINDOW_MEM_AREA,
			    CFG_SEC_ELF_DDR_SIZE);
	if (!data) {
		EMSG("Failed to get VA for sec.elf at PA 0x%lx",
		     (unsigned long)CFG_SEC_ELF_DDR_ADDR);
		return TEE_ERROR_GENERIC;
	}

	hdr = (const struct secdat_hdr *)data;

	if (hdr->magic1 != SECDAT_MAGIC1 ||
	    hdr->magic2 != SECDAT_MAGIC2) {
		EMSG("Invalid sec.elf magic: 0x%"PRIx32 "/0x%"PRIx32,
		     hdr->magic1, hdr->magic2);
		return TEE_ERROR_BAD_FORMAT;
	}

	*size = sizeof(*hdr) + hdr->size + TEE_SHA256_HASH_SIZE;

	if (*size > CFG_SEC_ELF_DDR_SIZE) {
		EMSG("sec.elf size %zu exceeds limit %zu",
		     *size, (size_t)CFG_SEC_ELF_DDR_SIZE);
		return TEE_ERROR_BAD_FORMAT;
	}

	*data_out = data;
	return TEE_SUCCESS;
}

static TEE_Result run_provisioning(bool *fuses_blown)
{
	TEE_Result res = TEE_ERROR_GENERIC;
	const uint8_t *data = NULL;
	size_t len = 0;

	res = discover_sec_elf(&data, &len);
	if (res != TEE_SUCCESS)
		return res;

	return PROVISION_EXECUTE(&PROVISION_BACKEND, data, len, fuses_blown);
}
#else
static TEE_Result run_provisioning(bool *fuses_blown)
{
	TEE_Result res = TEE_ERROR_GENERIC;
	uint8_t *snapshot = NULL;
	uint8_t *source = NULL;

	source = phys_to_virt(CFG_SEC_ELF_DDR_ADDR, PROVISION_WINDOW_MEM_AREA,
			      CFG_SEC_ELF_DDR_SIZE);
	if (!source)
		panic("Failed to map fuse provisioning input");

	/* Capture the bounded input before inspecting any fields. */
	snapshot = malloc(CFG_SEC_ELF_DDR_SIZE);
	if (!snapshot) {
		res = TEE_ERROR_OUT_OF_MEMORY;
		goto out;
	}
	memcpy(snapshot, source, CFG_SEC_ELF_DDR_SIZE);

	/*
	 * The security processor calls below may never return, so the window
	 * must not stay readable until the end of the run.
	 */
	if (IS_ENABLED(CFG_QCOM_PROVISION_BACKEND_TME))
		memzero_explicit(source, CFG_SEC_ELF_DDR_SIZE);

	if (IS_ENABLED(CFG_QCOM_TME_ARB)) {
		res = provision_commit_rollback();
		if (res != TEE_SUCCESS)
			goto out;
	}

	res = PROVISION_EXECUTE(&PROVISION_BACKEND, snapshot,
				CFG_SEC_ELF_DDR_SIZE, fuses_blown);

out:
	free_wipe(snapshot);
	memzero_explicit(source, CFG_SEC_ELF_DDR_SIZE);

	return res;
}
#endif

static TEE_Result execute_provisioning(void)
{
	TEE_Result res = TEE_ERROR_GENERIC;
	bool fuses_blown = false;

	res = run_provisioning(&fuses_blown);
	if (res == TEE_ERROR_ACCESS_DENIED) {
		IMSG("Fuse provisioning locked - write permission denied");
		return TEE_SUCCESS;
	} else if (res != TEE_SUCCESS) {
		EMSG("Fuse provisioning failed: 0x%"PRIx32, res);
		return res;
	}

	if (fuses_blown) {
		IMSG("Fuse provisioning completed successfully");
		provision_reset_device();
	}

	return TEE_SUCCESS;
}

/*
 * The security processor is reached through the FF-A communication service,
 * which is up only after the service group has run.
 */
#ifdef CFG_QCOM_PROVISION_BACKEND_TME
nex_driver_init_late(execute_provisioning);
#else
service_init(execute_provisioning);
#endif
