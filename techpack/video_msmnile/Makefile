# SPDX-License-Identifier: GPL-2.0-only
# auto-detect subdirs
ifeq ($(CONFIG_ARCH_SDM845), y)
include $(srctree)/techpack/video_msmnile/config/sdm845.conf
endif

ifeq ($(CONFIG_ARCH_SDM845), y)
LINUXINCLUDE    += -include $(srctree)/techpack/video_msmnile/config/sdm845.h
endif

# 4.19 uapi/trace headers this driver needs (5.4 lacks them, or ships a
# different msm_media_info.h); must come before the main include dirs.
LINUXINCLUDE    := -I$(srctree)/techpack/video_msmnile/include $(LINUXINCLUDE)

obj-y +=msm/
