/* SPDX-License-Identifier: BSD-2-Clause */
/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 */

#ifndef __PAS_POLICY_PLATFORM_H
#define __PAS_POLICY_PLATFORM_H

#include <auth/pas_policy.h>
#include <pta_qcom_pas.h>

/* Expected signing SW type of LPASS, the LMCUs and their DTBs */
static const struct pas_swid_entry pas_swid_map[] = {
	{ PAS_ID_LPASS, SECBOOT_ADSP_SW_TYPE },
	{ DTB_ID_LPASS, SECBOOT_Q6_ADSP_DTB_SW_TYPE },
	{ PAS_ID_LMCU0, SECBOOT_LPAICP_MISSION_MODE_SW_TYPE },
	{ PAS_ID_LMCU1, SECBOOT_LPAICP_MISSION_MODE_SW_TYPE },
	{ DTB_ID_LMCU0, SECBOOT_LPAICP_DTB_SW_TYPE },
	{ DTB_ID_LMCU1, SECBOOT_LPAICP_DTB_SW_TYPE },
};

#endif /* __PAS_POLICY_PLATFORM_H */
