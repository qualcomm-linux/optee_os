/* SPDX-License-Identifier: BSD-2-Clause */
/*
 * Copyright (c) 2026, Qualcomm Technologies, Inc. and/or its subsidiaries.
 */

#ifndef _DTB_CHIP_ID_H_
#define _DTB_CHIP_ID_H_

#define DTB_VERSION		0x00000100

/*
 * LPASS_QDSP6SS_BOOT_PARAMS4 platform info word:
 *   bits[31:24] platform type  (per PlatformInfoDefs.h)
 *   bits[23:16] platform subtype
 *   bits[15:8]  platform major version
 *   bits[7:0]   platform minor version
 */
#define DTB_PLATFORM_INFO(type, subtype, major, minor) \
	(((type) << 24) | ((subtype) << 16) | ((major) << 8) | (minor))

#endif /* _DTB_CHIP_ID_H_ */
