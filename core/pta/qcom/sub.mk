subdirs-$(CFG_QCOM_PAS_PTA) += pas

# Exposes secure-boot and anti-rollback fuse reads to user TAs.
CFG_QCOM_FUSE_PTA ?= n
subdirs-$(CFG_QCOM_FUSE_PTA) += fuse
subdirs-$(CFG_ICE_FS_ENC_PTA) += ice
