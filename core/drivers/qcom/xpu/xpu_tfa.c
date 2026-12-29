// SPDX-License-Identifier: BSD-2-Clause
/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * Dynamic XPU protection via the QTI TEE LSP in TF-A over FF-A.
 *
 * OP-TEE serializes VM lists into the shared page; TF-A deserializes them
 * and calls qti_accesscontrol_mem_assign() which handles all hardware.
 *
 * To release a protected region, call xpu_tfa_protect() with the src and
 * dst arrays swapped — the same pattern as the downstream ACTZAssign().
 *
 * Build with CFG_QCOM_XPU_TFA_TEST=y to enable the boot-time self-test.
 */

#include <drivers/qcom/el3_lsp_comm/el3_lsp_comm.h>
#include <drivers/qcom/xpu/xpu_tfa.h>
#include <initcall.h>
#include <string.h>
#include <tee/uuid.h>
#include <tee_api_types.h>
#include <trace.h>
#include <util.h>

static const TEE_UUID xpu_svc_uuid = XPU_TFA_SERVICE_UUID;

/* Maximum VM counts accepted to bound stack/buffer usage */
#define XPU_TFA_MAX_SRC_VMS	8U
#define XPU_TFA_MAX_DST_VMS	8U

/*
 * Maximum shared-page payload for ASSIGN:
 * header + max_src * 4 + max_dst * sizeof(xpu_tfa_vm_perm)
 */
#define XPU_ASSIGN_MAX_PAYLOAD	\
	(sizeof(struct xpu_assign_hdr) + \
	 XPU_TFA_MAX_SRC_VMS * sizeof(uint32_t) + \
	 XPU_TFA_MAX_DST_VMS * sizeof(struct xpu_tfa_vm_perm))

/*
 * Serialize the src/dst VM lists into a stack buffer and send via el3_lsp_comm.
 * Registers: regs[0]=cmd, regs[1]=addr, regs[2]=size.
 * The VM payload goes in the shared page (in_buf).
 */
static TEE_Result send_assign(paddr_t start, size_t size,
			      const uint32_t *src_vms, size_t src_count,
			      const struct xpu_tfa_vm_perm *dst_vms,
			      size_t dst_count)
{
	uint8_t buf[XPU_ASSIGN_MAX_PAYLOAD] = { };
	uint64_t regs[EL3_LSP_COMM_NUM_REGS] = { };
	struct xpu_assign_hdr *hdr = (struct xpu_assign_hdr *)buf;
	uint32_t *src_out = NULL;
	struct xpu_tfa_vm_perm *dst_out = NULL;
	size_t payload = 0;
	TEE_Result res = TEE_SUCCESS;

	if (!src_vms || !dst_vms)
		return TEE_ERROR_BAD_PARAMETERS;
	if (src_count > XPU_TFA_MAX_SRC_VMS || dst_count > XPU_TFA_MAX_DST_VMS)
		return TEE_ERROR_EXCESS_DATA;

	hdr->src_count = (uint32_t)src_count;
	hdr->dst_count = (uint32_t)dst_count;

	src_out = (uint32_t *)(buf + sizeof(*hdr));
	memcpy(src_out, src_vms, src_count * sizeof(uint32_t));

	dst_out = (struct xpu_tfa_vm_perm *)(src_out + src_count);
	memcpy(dst_out, dst_vms, dst_count * sizeof(*dst_vms));

	payload = sizeof(*hdr) +
		  src_count * sizeof(uint32_t) +
		  dst_count * sizeof(*dst_vms);

	regs[0] = XPU_FFA_CMD_ASSIGN;
	regs[1] = (uint64_t)start;
	regs[2] = (uint64_t)size;

	res = el3_lsp_comm_send_direct_req(&xpu_svc_uuid, regs,
				       buf, payload, NULL, NULL);
	if (res)
		return res;

	return regs[0] ? TEE_ERROR_GENERIC : TEE_SUCCESS;
}

TEE_Result xpu_tfa_protect(paddr_t start, size_t size,
			   const uint32_t *src_vms, size_t src_count,
			   const struct xpu_tfa_vm_perm *dst_vms,
			   size_t dst_count)
{
	return send_assign(start, size, src_vms, src_count, dst_vms, dst_count);
}


TEE_Result xpu_tfa_io_assign(paddr_t start, paddr_t end,
			     const struct xpu_tfa_vm_perm *dst_vms,
			     size_t dst_count)
{
	uint8_t buf[sizeof(uint32_t) +
		    XPU_TFA_MAX_DST_VMS * sizeof(struct xpu_tfa_vm_perm)] = { };
	uint64_t regs[EL3_LSP_COMM_NUM_REGS] = { };
	TEE_Result res = TEE_SUCCESS;
	size_t payload = 0;

	if (!dst_vms || dst_count > XPU_TFA_MAX_DST_VMS)
		return TEE_ERROR_BAD_PARAMETERS;

	*(uint32_t *)buf = (uint32_t)dst_count;
	memcpy(buf + sizeof(uint32_t), dst_vms,
	       dst_count * sizeof(struct xpu_tfa_vm_perm));
	payload = sizeof(uint32_t) + dst_count * sizeof(struct xpu_tfa_vm_perm);

	regs[0] = XPU_FFA_CMD_IO_ASSIGN;
	regs[1] = (uint64_t)start;
	regs[2] = (uint64_t)end;

	res = el3_lsp_comm_send_direct_req(&xpu_svc_uuid, regs,
					   buf, payload, NULL, NULL);
	if (res)
		return res;

	return regs[0] ? TEE_ERROR_GENERIC : TEE_SUCCESS;
}

TEE_Result xpu_tfa_vmidmt_map(uint32_t master, uint32_t stream,
			      uint32_t vmid, bool secure)
{
	uint64_t regs[EL3_LSP_COMM_NUM_REGS] = { };
	TEE_Result res = TEE_SUCCESS;

	regs[0] = XPU_FFA_CMD_VMIDMT_MAP;
	regs[1] = (uint64_t)master;
	regs[2] = (uint64_t)stream;
	regs[3] = (uint64_t)vmid;
	regs[4] = secure ? 1U : 0U;

	res = el3_lsp_comm_send_direct_req(&xpu_svc_uuid, regs,
				       NULL, 0, NULL, NULL);
	if (res)
		return res;

	return regs[0] ? TEE_ERROR_GENERIC : TEE_SUCCESS;
}

#ifdef CFG_QCOM_XPU_TFA_TEST
/*
 * Boot self-test: exercises the FF-A round-trip for protect and release.
 * Runs at service_init_late, after el3_lsp_comm_init().
 */
static TEE_Result xpu_tfa_self_test(void)
{
	const paddr_t addr = CFG_TZDRAM_START;
	const size_t  sz   = 0x10000;
	const uint32_t src[] = { AC_VM_HLOS };
	const struct xpu_tfa_vm_perm dst[] = {
		{ .vm = AC_VM_MSS_MSA, .perm = AC_PERM_R | AC_PERM_W }
	};
	TEE_Result res = TEE_SUCCESS;

	IMSG("xpu_tfa: self-test protect addr=%#" PRIxPA " size=%zu", addr, sz);
	res = xpu_tfa_protect(addr, sz, src, ARRAY_SIZE(src), dst, ARRAY_SIZE(dst));
	if (res) {
		EMSG("xpu_tfa: protect FAILED res=%#x", res);
		return res;
	}

	IMSG("xpu_tfa: self-test release addr=%#" PRIxPA " size=%zu", addr, sz);
	{
		const uint32_t rel_src[] = { AC_VM_MSS_MSA };
		const struct xpu_tfa_vm_perm rel_dst[] = {
			{ .vm = AC_VM_HLOS, .perm = AC_PERM_R | AC_PERM_W }
		};

		res = xpu_tfa_protect(addr, sz,
				      rel_src, ARRAY_SIZE(rel_src),
				      rel_dst, ARRAY_SIZE(rel_dst));
	}
	if (res) {
		EMSG("xpu_tfa: release FAILED res=%#x", res);
		return res;
	}

	IMSG("xpu_tfa: self-test PASSED");
	return TEE_SUCCESS;
}
service_init_late(xpu_tfa_self_test);
#endif /* CFG_QCOM_XPU_TFA_TEST */
