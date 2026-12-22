/* SPDX-License-Identifier: BSD-2-Clause */
/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 */

#ifndef CHIPINFO_H
#define CHIPINFO_H

#include <stdbool.h>
#include <stdint.h>
#include <tee_api_types.h>

/*
 * Chip version type with major number in the upper 16 bits and minor
 * number in the lower 16 bits.  For example:
 *   1.0 -> 0x00010000
 *   2.3 -> 0x00020003
 * The CHIPINFO_VERSION macro should be used to generate the appropriate
 * comparison value as the format is not guaranteed to remain unchanged.
 */

#define CHIPINFO_VERSION(major, minor) (((major) << 16) | (minor))
#define CHIPINFO_VERSION_UNKNOWN 0

/*
 * Hardware part identifiers, used to query whether a subsystem is fused
 * off. Values match the SMEM disabled-features table layout and must not
 * be reordered.
 */
enum chipinfo_part {
	CHIPINFO_PART_UNKNOWN = 0,
	CHIPINFO_PART_GPU = 1,
	CHIPINFO_PART_VIDEO = 2,
	CHIPINFO_PART_CAMERA = 3,
	CHIPINFO_PART_DISPLAY = 4,
	CHIPINFO_PART_AUDIO = 5,
	CHIPINFO_PART_MODEM = 6,
	CHIPINFO_PART_WLAN = 7,
	CHIPINFO_PART_COMP = 8,
	CHIPINFO_PART_SENSORS = 9,
	CHIPINFO_PART_NPU = 10,
	CHIPINFO_PART_SPSS = 11,
	CHIPINFO_PART_NAV = 12,
	CHIPINFO_PART_COMPUTE_1 = 13,
	CHIPINFO_PART_DISPLAY_1 = 14,
	CHIPINFO_PART_NSP = 15,
	CHIPINFO_PART_EVA = 16,
	CHIPINFO_PART_PCIE = 17,
	CHIPINFO_PART_CPU = 18,
	CHIPINFO_PART_DDR = 19,
	CHIPINFO_PART_SLC = 20,
	CHIPINFO_PART_APSS_COMMON = 21,
	CHIPINFO_PART_OOB = 22,
	CHIPINFO_PART_LSR = 23,

	CHIPINFO_NUM_PARTS,
	CHIPINFO_PART_32BITS = 0x7FFFFFFF
};

/* Cap on entries in the per-instance table (format >= 23). */
#define CHIPINFO_MAX_PART_INSTANCES	32U

/*
 * Chip identification type.  Any new ids must be added to the end.
 */
enum chipinfo_id {
	CHIPINFO_ID_UNKNOWN = 0,

	CHIPINFO_ID_QM_AGATTI = 441,
	CHIPINFO_ID_QMP_AGATTI = 471,
	CHIPINFO_ID_QCM_AGATTI = 473,
	CHIPINFO_ID_QCS_AGATTI = 474,
	CHIPINFO_ID_SM_KODIAK = 475,
	CHIPINFO_ID_SC_KODIAK_CHROME = 487,
	CHIPINFO_ID_SC_KODIAK_WINDOWS = 488,
	CHIPINFO_ID_QCM_KODIAK = 497,
	CHIPINFO_ID_QCS_KODIAK = 498,
	CHIPINFO_ID_SMP_KODIAK = 499,
	CHIPINFO_ID_SM_KODIAK_LTE_ONLY = 515,
	CHIPINFO_ID_QRB_AGATTI = 524,
	CHIPINFO_ID_SA_LEMANSAU_IVI = 532,
	CHIPINFO_ID_SA_LEMANSAU_ADAS_H = 533,
	CHIPINFO_ID_SA_LEMANSAU_IVI_ADAS = 534,
	CHIPINFO_ID_SA_LEMANSAU_ADAS = 535,
	CHIPINFO_ID_SCP_KODIAK = 546,
	CHIPINFO_ID_SC_8CGEN3 = 553,
	CHIPINFO_ID_SCP_8CGEN3 = 563,
	CHIPINFO_ID_KODIAK_SCP_7CGEN3 = 567,
	CHIPINFO_ID_QCS_KODIAK_LITE = 575,
	CHIPINFO_ID_QCM_KODIAK_LITE = 576,
	CHIPINFO_ID_SA_MONACOAU_ADAS = 605,
	CHIPINFO_ID_SA_MONACOAU_IVI = 606,
	CHIPINFO_ID_SA_MONACOAU_SRV1L = 607,
	CHIPINFO_ID_SA_LEMANSAU_IVI_ADAS_L = 619,
	CHIPINFO_ID_SA_MONACOAU_SRV1L_FFC = 620,
	CHIPINFO_ID_QWM_AGATTI = 621,
	CHIPINFO_ID_QWS_AGATTI = 622,
	CHIPINFO_ID_SMP_NORDAU = 648,
	CHIPINFO_ID_QRB_LEMANS = 656,
	CHIPINFO_ID_SM_ELIZA = 659,
	CHIPINFO_ID_QCS_LEMANS = 667,
	CHIPINFO_ID_QCS_MONACO_INDUSTRIAL_SAFE = 674,
	CHIPINFO_ID_QCS_MONACO_INDUSTRIAL = 675,
	CHIPINFO_ID_QCS_LEMANS_INDUSTRIAL = 676,
	CHIPINFO_ID_SMP_ELIZA = 686,
	CHIPINFO_ID_QAM8397P = 689,
	CHIPINFO_ID_QAM8797P = 690,
	CHIPINFO_ID_QAIM200H = 691,
	CHIPINFO_ID_QAIM200L = 692,
	CHIPINFO_ID_SA_MONACOAU_FLEX = 695,
	CHIPINFO_ID_QMB715 = 720,
	CHIPINFO_ID_QNA_PALOMA = 721,
	CHIPINFO_ID_CQ7790M = 731,
	CHIPINFO_ID_CQ7790S = 732,
	CHIPINFO_ID_CQM_SHIKRA = 756,
	CHIPINFO_ID_CQS_SHIKRA = 758,
	CHIPINFO_ID_IQS_SHIKRA = 759,
	CHIPINFO_ID_SAR_REDBUD = 785,
	CHIPINFO_ID_SAR_REDBUD_L = 786,
	CHIPINFO_ID_IQ10_NORDAU = 798,
	CHIPINFO_ID_QAIM250 = 803,

	CHIPINFO_NUM_IDS,
	CHIPINFO_ID_32BITS = 0x7FFFFFFF
};

/*
 * Chip Family type.  The family type of the chip we are running on.
 * Each family may include multiple chip ids.
 *
 * NOTE: "Family" refers to a base device and any of its revisions,
 * e.g. CHIPINFO_FAMILY_8996 is used for MSM8996 v1, 2, 3, and APQ8096.
 * It bears no connection to the actual architecture family.
 */
enum chipinfo_family {
	CHIPINFO_FAMILY_UNKNOWN = 0,

	CHIPINFO_FAMILY_AGATTI = 110,
	CHIPINFO_FAMILY_KODIAK = 118,
	CHIPINFO_FAMILY_LEMANSAU = 131,
	CHIPINFO_FAMILY_MONACOAU = 145,
	CHIPINFO_FAMILY_NORDAU = 156,
	CHIPINFO_FAMILY_ELIZA = 159,
	CHIPINFO_FAMILY_SHIKRA = 176,
	CHIPINFO_FAMILY_REDBUD = 186,

	CHIPINFO_NUM_FAMILIES,
	CHIPINFO_FAMILY_32BITS = 0x7FFFFFFF
};

/*
 * Returns the version of the chip as a major.minor value (see
 * CHIPINFO_VERSION).
 */
uint32_t chipinfo_get_chip_version(void);

/*
 * Returns the chip ID as an enum chipinfo_id.
 */
enum chipinfo_id chipinfo_get_chip_id(void);

/*
 * Returns the chip's family as an enum chipinfo_family. This has no
 * connection to the architectural family - it's used to group all
 * revisions of a specific chip.
 */
enum chipinfo_family chipinfo_get_chip_family(void);

/*
 * Initialize the ChipInfo driver.
 *
 * Return: TEE_SUCCESS on success, or another TEE_ERROR_* value on failure.
 */
TEE_Result qti_chipinfo_init(void);

/*
 * Returns true if the given part instance is fused off on this SKU.
 * part_idx 0 checks the flat disabled-features table; part_idx > 0
 * searches the per-instance disabled feature table (SMEM format >= 23).
 * Returns false (assume present) when uninitialized, out of range,
 * or no matching entry exists.
 */
bool chipinfo_is_part_disabled(enum chipinfo_part part, uint32_t part_idx);

#endif /* CHIPINFO_H */
