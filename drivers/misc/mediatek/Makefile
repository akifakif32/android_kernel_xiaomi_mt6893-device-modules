# SPDX-License-Identifier: GPL-2.0
export MTK_PLATFORM := $(subst ",,$(CONFIG_MTK_PLATFORM))
obj-$(CONFIG_MTK_SLBC) += slbc/
obj-$(CONFIG_MTK_CM_MGR) += cm_mgr/
obj-$(CONFIG_MTK_CM_MGR_LEGACY_V0) += cm_mgr_legacy_v0/
# Only in BUILD.bazel before: the CM manager of MT6893 (cm_mgr_legacy_v1)
obj-$(CONFIG_MTK_CM_MGR_LEGACY_V1) += cm_mgr_legacy_v1/
obj-$(CONFIG_MTK_QOS_FRAMEWORK) += qos/
# Only in BUILD.bazel before: DCM (4.14 built base/power/dcm_v1 for MT6893)
obj-$(CONFIG_MTK_DCM_COMMON) += dcm/
obj-$(CONFIG_NFC_CHIP_SUPPORT) += nfc/
obj-$(CONFIG_MTK_ECCCI_DRIVER) +=  eccci/
# Only in BUILD.bazel before (ccci_util_lib, ccmni); their Makefiles gate themselves on these symbols
obj-$(CONFIG_MTK_ECCCI_DRIVER) += ccci_util/
obj-$(CONFIG_MTK_NET_CCMNI) += ccmni/
# set_rps_map() for ccmni comes from MTK's rps_perf module (only in BUILD.bazel before)
obj-$(CONFIG_MTK_NET_RPS) += rps/
obj-$(CONFIG_MTK_MEMORY_BLOCK) += memblock/
obj-$(CONFIG_MTK_TINYSYS_SSPM_SUPPORT) += sspm/
obj-$(CONFIG_MTK_TINYSYS_MCUPM_SUPPORT) += mcupm/
obj-$(CONFIG_MTK_ET) += et/
obj-$(CONFIG_MMPROFILE) += mmp/
obj-$(CONFIG_MMEVENT) += mme/
obj-$(CONFIG_MTK_APUSYS_SUPPORT) += apusys/
# MT6893 runs the secure video path on GenieZone (MTEE): 4.14 had
# CONFIG_MTK_GZ_KREE and CONFIG_MTK_SVP_ON_MTEE_SUPPORT, and the agate GZ
# firmware answers (mTEE_SDK 2.2.2, trusty API 5). The vcodec, MDP and
# secure heap need GZ and the trusted memory subsystem, which were only
# built by Bazel.
obj-$(CONFIG_MTK_TRUSTED_MEMORY_SUBSYSTEM) += trusted_mem/
obj-$(CONFIG_MTK_ENABLE_GENIEZONE) += geniezone/
obj-$(CONFIG_ISE_TRUSTY) += ise_trusty/
obj-$(CONFIG_MTK_ISE_LPM_SUPPORT) += ise_lpm/
obj-$(CONFIG_MTK_SECURITY_SW_SUPPORT) += masp/
obj-$(CONFIG_MTK_USB_TYPEC) += typec/
obj-$(CONFIG_EXTCON_MTK_USB) += extcon/
obj-$(CONFIG_MTK_CAMERA_ISP_SUPPORT) += cameraisp/
obj-$(CONFIG_MTK_CAMERA_MEM_SUPPORT) += camera_mem/
obj-$(CONFIG_MTK_CAM_TIMESYNC) += cam_timesync/
obj-$(CONFIG_MTK_CMDQ_MBOX_EXT) += cmdq/
obj-$(CONFIG_MTK_MDP) += mdp/
#obj-$(CONFIG_MTK_JPEG) += jpeg/
#obj-$(CONFIG_MTK_VDEC_FMT) += vdec_fmt/
#obj-$(CONFIG_MTK_VIDEOGO) += videogo/
obj-$(CONFIG_MTK_DVFSRC_HELPER) += dvfsrc/
obj-$(CONFIG_MTK_V4L2_LENS) += lens/
obj-$(CONFIG_MTK_LENS)      += lens/
# Only in BUILD.bazel before (flashlight, mtk-composite); the v4l2/ sensor-flash chips are not on agate
obj-$(CONFIG_MTK_FLASHLIGHT) += flashlight/
obj-$(CONFIG_MMSTAT_TRACER) += mmstat/
obj-$(CONFIG_MTK_SSC_MODULE) += ssc/
obj-$(CONFIG_MTK_SWPM_MODULE) += swpm/
obj-$(CONFIG_MTK_SWPM_MODULE_LEGACY) += swpm_legacy/
# Bazel builds these; Kbuild needs the directory.
obj-$(CONFIG_MTK_LPM_LEGACY) += lpm_legacy/
obj-$(CONFIG_MTK_IMGSENSOR_ISP3_Z) += imgsensor/src/
obj-$(CONFIG_MTK_IMGSENSOR_ISP3_M) += imgsensor/src/
obj-$(CONFIG_MTK_IMGSENSOR_ISP4_T) += imgsensor/src/
obj-$(CONFIG_MTK_IMGSENSOR_ISP4_C) += imgsensor/src/
obj-$(CONFIG_MTK_IMGSENSOR) += imgsensor/src/
obj-$(CONFIG_MTK_IMGSENSOR_ISP6S_MON) += imgsensor/src/
obj-$(CONFIG_MTK_IMGSENSOR_ISP6S_MOU) += imgsensor/src/
obj-$(CONFIG_MTK_IMGSENSOR_ISP6S_LAG) += imgsensor/src/
obj-$(CONFIG_MTK_CAM_CAL_ISP3_Z) += cam_cal/
obj-$(CONFIG_MTK_CAM_CAL_ISP3_M) += cam_cal/
obj-$(CONFIG_MTK_CAM_CAL_ISP4_T) += cam_cal/
obj-$(CONFIG_MTK_CAM_CAL_ISP4_C) += cam_cal/
obj-$(CONFIG_MTK_CAM_CAL) += cam_cal/
obj-$(CONFIG_MTK_CAM_CAL_ISP6S_MON) += cam_cal/
obj-$(CONFIG_MTK_CAM_CAL_ISP6S_MOU) += cam_cal/
obj-$(CONFIG_MTK_CAM_CAL_ISP6S_LAG) += cam_cal/
#obj-$(CONFIG_MTK_CONN_MD) += conn_md/
obj-$(CONFIG_MTK_AEE_FEATURE) += aee/
obj-$(CONFIG_MTK_BOOT_COMMON) += boot_common/
#obj-$(CONFIG_MTK_CLKBUF_CTRL) += clkbuf/
#obj-$(CONFIG_MTK_SRCLKEN_RC) += srclken_rc/
obj-$(CONFIG_MTK_HWCCF) += hwccf/
obj-$(CONFIG_MTK_POWER_THROTTLING_COMMON) += power_throttling/
obj-$(CONFIG_MTK_PMIC_PROTECT) += pmic_protect/
obj-$(CONFIG_MTK_PMIC_TIA) += pmic_tia/
obj-$(CONFIG_MTK_MDPM) += mdpm/
obj-$(CONFIG_MTK_MDPM_LEGACY) += mdpm_v1/
obj-$(CONFIG_MTK_PBM) += pbm/
# obj-$(CONFIG_MTK_CG_PEAK_POWER_THROTTLING) += cg_ppt/
obj-$(CONFIG_MTK_CCU) += ccu/src/
obj-$(CONFIG_MEDIATEK_CPU_DVFS) += cpufreq_v2/
obj-$(CONFIG_MTK_UNIFIED_POWER) += upower/
obj-$(CONFIG_MTK_PTPOD_GPU) += eemgpu/
obj-$(CONFIG_MTK_PTPOD_LEGACY) += eem_v2/
obj-$(CONFIG_MTK_MKP) += mkp/
obj-$(CONFIG_MTK_STATIC_POWER) += leakage_table/
obj-$(CONFIG_MTK_STATIC_POWER_LEGACY) += leakage_table_v2/
obj-$(CONFIG_MTK_VOW_SUPPORT) += vow/
obj-$(CONFIG_MTK_PERFORMANCE_MODULE) += performance/
# obj-$(CONFIG_MTK_PERF_COMMON) += perf_common/
# obj-$(CONFIG_MTK_AUDIODSP_SUPPORT) += adsp/
# obj-$(CONFIG_MTK_AUDIO_IPI) += audio_ipi/
obj-$(CONFIG_MTK_AUDIODSP_LEGACY) += adsp_legacy/ audio_ipi_legacy/
obj-$(CONFIG_MTK_HANG_DETECT) += monitor_hang/
obj-$(CONFIG_MTK_SCHEDULER) += sched/
obj-$(CONFIG_MTK_CROSS_SCHEDULER) += cross_sched/
obj-$(CONFIG_MTK_AMMS) += memory-amms/
obj-$(CONFIG_MTK_SDA) += sda/
obj-$(CONFIG_MTK_MDDP_SUPPORT) += mddp/
obj-$(CONFIG_MTK_TINYSYS_SCP_SUPPORT) += scp/
obj-$(CONFIG_MTK_SENSOR_SUPPORT) += sensor/
# The Elliptic ultrasound proximity of the Xiaomi 11T (agate), as on 4.14
obj-$(CONFIG_MTK_ULTRASND_PROXIMITY) += elliptic/
obj-$(CONFIG_MTK_DRAM_LOG_STORE) += log_store/
obj-$(CONFIG_MTK_PRINTK) += mtprintk/
# obj-$(CONFIG_MTK_TASK_TURBO) += task_turbo/
obj-$(CONFIG_INTERCONNECT_MTK_EXTENSION) += mtk-interconnect/
obj-$(CONFIG_MTK_MMDVFS) += mmdvfs/
obj-$(CONFIG_MTK_MMDEBUG) += mmdebug/
obj-$(CONFIG_MTK_VMM_SPM) += vmm_spm/
obj-$(CONFIG_MTK_VMM_NOTIFIER) += vmm/
obj-$(CONFIG_MTK_MMINFRA) += mminfra/
obj-$(CONFIG_MTK_HW_SEMAPHORE) += hw_sem/
obj-$(CONFIG_DEVICE_MODULES_MTK_SMI) += smi/
obj-$(CONFIG_DEVICE_MODULES_MTK_IOMMU) += iommu/
#obj-$(CONFIG_INTERCONNECT_MTK_MMQOS_COMMON) += mmqos/
obj-$(CONFIG_MTK_MM_MONITOR) += mm_monitor/
obj-$(CONFIG_MTK_GATE_IC) += gate_ic/
# /dev/drm_wv for the Widevine L1 client of the TEE (TLCMdw opens it; without
# it Widevine falls back to L3). Commented out in the import, like geniezone/.
obj-$(CONFIG_MTK_WIDEVINE_DRM) += widevine_drm/

# /dev/ion with the 4.14 ION ABI on DMA-BUF heaps, for the vendor userspace
# built for 4.14 (libion_mtk: camera HAL, MDP framework, codecs).
obj-$(CONFIG_MTK_ION_LEGACY_ABI) += ion_legacy/
# The MTK PWM driver of BUILD.bazel (mtk-pwm), which the IR transmitter uses.
obj-$(CONFIG_MTK_PWM) += pwm/
# /dev/irtx of the 4.14 kernel, for the stock consumer IR HAL.
obj-$(CONFIG_MTK_IRTX_LEGACY) += irtx_legacy/
obj-$(CONFIG_USB_SWITCH_ET7480) += et7480/
obj-$(CONFIG_MTK_PGBOOST) += pgboost/
obj-$(CONFIG_MTK_ZRAM) += mtk_zram/
obj-$(CONFIG_MTK_MBRAINK)      += mbraink/
#obj-$(CONFIG_MTK_I3C_I2C_WRAP) += i3c_i2c_wrap/
#obj-$(CONFIG_MTK_IPS_HELPER) += ips/
obj-$(CONFIG_MEDIATEK_MCDI) += mcdi/
obj-$(CONFIG_MTK_CPUHOTPLUG) += cpuhotplug/
obj-$(CONFIG_MTK_HPS_V3) += hps_v3/
obj-$(CONFIG_MEDIATEK_CPUIDLE) += cpuidle/
obj-$(CONFIG_MTK_SPM) += spm/
obj-$(CONFIG_MTK_SPM_V0) += spm/
obj-$(CONFIG_MTK_POWER_GS_LEGACY) += power_gs_v1/
obj-$(CONFIG_MTK_VIDEOCODEC_DRIVER) += videocodec/
obj-$(CONFIG_MTK_LEGACY_THERMAL) += thermal/
obj-$(CONFIG_MTK_COMBO) += connectivity/
obj-$(CONFIG_MTK_BTIF) += btif/
obj-$(CONFIG_MTK_PPM_V3) += ppm_v3/
obj-$(CONFIG_MTK_MT6382_BDG) += spi_slave_drv/
obj-$(CONFIG_MTK_SPM_CAREVENT) += carevent/
obj-$(CONFIG_ARM) += arm_div/
obj-$(CONFIG_MTK_KCOMPRESSD) += kcompressd/
obj-$(CONFIG_ROOTFS_CHECK) += rootfs_check/
obj-$(CONFIG_MTK_SPM_VHOST_DMABUF_PHYS) += vhost_dmabuf_phys/
