/* SPDX-License-Identifier: BSD-2-Clause */
/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <drivers/qcom/platforminfo/platforminfo.h>
#include <drivers/qcom/platforminfo/platforminfodefs.h>
#include <drivers/qcom/smem/smem.h>
#include <initcall.h>
#include <inttypes.h>
#include <trace.h>

#include "platforminfo_internal.h"

static struct platforminfo_ctxt platforminfo_ctxt;

/*
 * Return true if an array containing num elements of elem_size fits
 * completely inside the SMEM item beginning at offset.
 *
 * Division is used instead of num * elem_size to prevent integer overflow.
 */
static bool smem_region_fits(size_t size, uint32_t offset, uint32_t num,
			     size_t elem_size)
{
	if (!num)
		return true;

	if (!offset || offset > size || !elem_size)
		return false;

	return num <= (size - offset) / elem_size;
}

enum platforminfo_type platforminfo_get_platform(void)
{
	if (!platforminfo_ctxt.initialized)
		return PLATFORMINFO_TYPE_UNKNOWN;

	return platforminfo_ctxt.platform;
}

TEE_Result
platforminfo_get_platform_info(struct platforminfo_info *info)
{
	if (!info)
		return TEE_ERROR_BAD_PARAMETERS;

	if (!platforminfo_ctxt.initialized)
		return TEE_ERROR_BAD_STATE;

	info->platform = platforminfo_ctxt.platform;
	info->version = platforminfo_ctxt.version;
	info->subtype = platforminfo_ctxt.subtype;
	info->fusion = platforminfo_ctxt.fusion;
	info->oem_variant_id = platforminfo_ctxt.oem_variant_id;

	return TEE_SUCCESS;
}

bool platforminfo_is_fusion(void)
{
	if (!platforminfo_ctxt.initialized)
		return false;

	return platforminfo_ctxt.fusion;
}

TEE_Result platforminfo_get_key_value(enum platforminfo_key key,
				      uint32_t *value)
{
	uint32_t i = 0U;

	if (!value)
		return TEE_ERROR_BAD_PARAMETERS;

	if (!platforminfo_ctxt.initialized)
		return TEE_ERROR_BAD_STATE;

	if (key == PLATFORMINFO_KEY_UNKNOWN ||
	    (uint32_t)key >= PLATFORMINFO_NUM_KEYS)
		return TEE_ERROR_BAD_PARAMETERS;

	for (i = 0U; i < platforminfo_ctxt.num_kvps; i++) {
		if (platforminfo_ctxt.kvps[i].key == (uint32_t)key) {
			*value = platforminfo_ctxt.kvps[i].value;
			return TEE_SUCCESS;
		}
	}

	return TEE_ERROR_ITEM_NOT_FOUND;
}

uint32_t platforminfo_get_oem_variant(void)
{
	if (!platforminfo_ctxt.initialized)
		return PLATFORMINFO_OEM_VARIANT_UNKNOWN;

	return platforminfo_ctxt.oem_variant_id;
}

TEE_Result qti_platforminfo_init(void)
{
	const struct platforminfo_kvp *smem_kvps = NULL;
	const struct platforminfo_smem *smem = NULL;
	void *smem_ptr = NULL;
	size_t size = 0U;
	uint32_t format = 0U;
	uint32_t platform = 0U;
	uint32_t num_kvps = 0U;
	uint32_t kvps_offset = 0U;
	uint32_t i = 0U;
	TEE_Result res = TEE_SUCCESS;

	if (platforminfo_ctxt.initialized)
		return TEE_ERROR_BAD_STATE;

	res = qti_smem_init();
	if (res != TEE_SUCCESS && res != TEE_ERROR_BAD_STATE)
		return res;

	/*
	 * PlatformInfo and ChipInfo are stored in the socinfo SMEM item
	 * populated by boot firmware.
	 */
	res = qti_smem_lookup(QTI_SMEM_HOST_COMMON,
			      SMEM_HW_SW_BUILD_ID,
			      QTI_SMEM_FLAG_NONE,
			      &smem_ptr, &size);
	if (res != TEE_SUCCESS)
		return res;

	if (!smem_ptr || size < sizeof(uint32_t))
		return TEE_ERROR_BAD_FORMAT;

	smem = smem_ptr;
	format = smem->format;

	/*
	 * Format V17 is the minimum format supported by this driver.
	 *
	 * All basic PlatformInfo fields were introduced before V17 and V17
	 * adds the OEM variant ID. Check both the advertised format and the
	 * returned SMEM size before accessing those fields.
	 */
	if (format < PLATFORMINFO_FORMAT_V17 ||
	    size < PLATFORMINFO_SMEM_SIZE_V17) {
		EMSG("platforminfo: unsupported SMEM format %" PRIu32
		     ", size %zu", format, size);
		return TEE_ERROR_BAD_FORMAT;
	}

	/*
	 * Cache basic PlatformInfo information.
	 */
	platform = smem->platform_type;

	if (platform >= PLATFORMINFO_NUM_TYPES)
		platform = PLATFORMINFO_TYPE_UNKNOWN;

	platforminfo_ctxt.platform =
		(enum platforminfo_type)platform;
	platforminfo_ctxt.version = smem->platform_version;
	platforminfo_ctxt.subtype = smem->platform_subtype;
	platforminfo_ctxt.fusion = smem->fusion != 0U;
	platforminfo_ctxt.oem_variant_id = smem->oem_variant_id;

	/*
	 * KVP metadata was introduced in SMEM format V18.
	 *
	 * V17 is therefore valid PlatformInfo data but does not contain
	 * num_kvps or kvps_offset.
	 */
	if (format >= PLATFORMINFO_FORMAT_V18) {
		if (size < PLATFORMINFO_SMEM_SIZE_V18) {
			EMSG("platforminfo: truncated V18 SMEM item");
			return TEE_ERROR_BAD_FORMAT;
		}

		num_kvps = smem->num_kvps;
		kvps_offset = smem->kvps_offset;

		if (num_kvps > PLATFORMINFO_MAX_KVPS) {
			EMSG("platforminfo: %" PRIu32
			     " KVPs exceeds maximum %u",
			     num_kvps, PLATFORMINFO_MAX_KVPS);
			return TEE_ERROR_EXCESS_DATA;
		}

		/*
		 * Validate the complete KVP array before dereferencing the
		 * firmware-provided offset.
		 */
		if (!smem_region_fits(size, kvps_offset, num_kvps,
				      sizeof(*smem_kvps))) {
			EMSG("platforminfo: invalid KVP array");
			return TEE_ERROR_BAD_FORMAT;
		}

		if (num_kvps) {
			/*
			 * TZ PlatformInfo stores each KVP as two uint32_t
			 * values: nKey followed by nValue. struct
			 * platforminfo_kvp mirrors that representation.
			 */
			smem_kvps = (const struct platforminfo_kvp *)
				((uintptr_t)smem + kvps_offset);

			for (i = 0U; i < num_kvps; i++) {
				platforminfo_ctxt.kvps[i].key =
					smem_kvps[i].key;
				platforminfo_ctxt.kvps[i].value =
					smem_kvps[i].value;
			}
		}

		platforminfo_ctxt.num_kvps = num_kvps;
	}

	platforminfo_ctxt.initialized = true;

	return TEE_SUCCESS;
}

early_init(qti_platforminfo_init);