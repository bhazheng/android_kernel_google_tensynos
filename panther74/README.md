# Pixel 7 (Panther, GS201) from ACK 7.3 to Linux 7.4

**Build status**  [Run 50953016295](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50953016295) passed the GS201 and ACK checks and compiled the Google module targets with zero warnings in both compile logs. Kbuild emitted 228 module descriptions. See the [warning audit](warnings.md). The separate production overlay checker reports its own device-tree warnings. A compile-only pass does not establish module linking or device boot. Do not flash build probes.

## ACK 7.3 patch series

The [ordered series](ack73/series) contains 38 Git format-patch messages. Each represents one porting commit on the combined ACK and Google driver tree. The new subjects group the ACK adaptations by subsystem. The 406 donor commits have their own ledger below. The separate upstream 7.4 comparison still uses gs201.patch.

Use [apply-ack73.sh](apply-ack73.sh) for an unpacked build tree. It checks the complete series before applying any changes. To import the patches as individual commits, start from a clean Git checkout of the pinned ACK with the donor google-modules tree already committed at its root. From the workspace containing panther74 and linux, run the following in Bash instead of apply-ack73.sh.

```bash
mapfile -t series < panther74/ack73/series
git -C linux am --whitespace=error "${series[@]/#/../panther74/ack73/}"
```

Push to panther-ack73-compile for compile-only checks. The panther-7.4-bringup branch also builds Image and links the modules.

## Compiler toolchain

CI uses [Neutron Clang 06092026](https://github.com/Neutron-Toolchains/clang-build-catalogue/releases/download/06092026/neutron-clang-06092026.tar.zst) (LLVM `24.0.0git`, commit `f42c87ba2c70`, SHA256 pinned in [neutron-clang.sh](neutron-clang.sh)) and `pahole` `v1.29` (pinned in [pahole.sh](pahole.sh), required because Ubuntu 24.04's `dwarves` `1.25` hits its hardcoded 4096 per-CPU variable BTF limit on ACK 7.3). Because Neutron Clang `06092026` targets Arch Linux glibc 2.43, the setup script automatically patches ELF interpreter/rpath with Arch `glibc` and `gcc-libs` if needed on older hosts. Inspect `logs/toolchain.txt` and `logs/resolved.config` for each new run.

## What changed for ACK 7.3.2

| CI evidence | Interpretation |
| --- | --- |
| [Run 50754727817](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50754727817) | Overlay and resolved-config checks passed. Added libdw-dev for gendwarfksyms. |
| [Run 50755112817](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50755112817) | Ten UFS errors. Updated timers, trace definitions, request quiescing and wrapped-key field access. |
| [Run 50755733190](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50755733190) | UFS object linked. Changed GPIO setters to return status and moved suspend callbacks to struct syscore. |
| [Run 50756192551](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50756192551) | First keep-going SoC build exposed 252 compiler diagnostics across 68 files. |
| [Run 50757871494](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50757871494) | 60 errors remained after clock, timer, GPIO, thermal, devfreq and other API updates. |
| [Run 50758858721](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50758858721) | One error remained after PCIe, IOMMU, media, CPIF, CPUFreq and USB changes. Replaced the MFC internal registration call with the public wrapper. |
| [Run 50759372631](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50759372631) | The GS201 stage passed. The all-module run stalled with an unset WLAN source root and was cancelled. |
| [Run 50945517701](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50945517701) | The full module pass terminated with 390 compiler errors after restoring the donor KBUILD_OPTIONS logic. Mali reported 154 errors, WLAN 53, display 47 and BMS 39. The driver selection changed between runs. |
| [Run 50947616369](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50947616369) | 228 Kbuild module descriptions and 62 compiler errors. AoC 23, WLAN 18, Mali 14, touch 4, amplifiers 3. UWB built with the original warning policy. |
| [Run 50949334972](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50949334972) | One error remained in the BCM4389 remain-on-channel callback. The USB core and xHCI object checks passed. |
| [Run 50950001382](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50950001382) | Full `vmlinux.o` linked cleanly; `modpost` reported 7 errors across 4 root causes (`DMA_BUF_HEAP` namespace in `aoc_core` and `samsung_dma_heap`, `DRM_DISPLAY_DSC_HELPER` in `gs-panel`, and `irq_get_nr_irqs()` replacing `nr_irqs` in `gs_acpm`). |
| [Run 50961043601](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50961043601) | Switched to Neutron Clang `06092026` (`24.0.0git`) with all 4 modpost fixes integrated. Both compile stages passed with 228 module targets, 0 errors, 0 module warnings, and 1 Clang 24 uninitialized-variable catch in `gs-devfreq.c` (subsequently fixed to match Google 6.18 GS101). |
| [Run 50962863743](https://github.com/bhazheng/panther-ack73-ci/actions/runs/50962863743) | Neutron Clang `06092026` passed both compile stages with **0 warnings**, passed `modpost` across `vmlinux` + all 228 modules with **0 errors**, and linked `.tmp_vmlinux1`. BTF generation stopped on Ubuntu 24.04's `pahole` 1.25 4096 per-CPU variable limit; switched CI to pinned `pahole v1.29`. |

The first six rows cover the GS201 compile stage. The later all-module stage also includes Mali, display, BMS, Wi-Fi, AoC and other sibling trees. A compiled object still needs exported symbols at modpost and probe testing on Panther.

### Driver review notes

* The 228 Google module targets in run 50947616369 matched 173 of 201 bare vendor_kernel_boot names and 54 of 66 bare vendor_dlkm names. The additional target was drv2624. These counts exclude kernel/ paths and do not establish link or load success. The donor includes CS35L45 entries while Panther uses CS35L41. Its defconfig selects S2MPU passthrough. Review the missing lists against the exact device before packaging.
* BCM4389 does not implement a separate receive address during remain-on-channel. A request for a different address returns EOPNOTSUPP. Test Wi-Fi Direct discovery and off-channel action frames.

* Mali uses the donor Android default of non-migrating GPU pages. ACK only permits movable operations for specific page types. The legacy migration module parameter and callbacks are removed. Test GPU memory pressure, suspend, SSCD binding and reclaim before considering this fit for device use.

* The module stage reports compiler errors and Kbuild module descriptions separately. A .mod file identifies a build target even if linking fails. Inspect logs/module-targets.txt, logs/errors.txt and logs/modules.log together.
* Test AoC USB playback and capture across suspend and resume. The port restores the two donor USB bypass hooks and exports the xHCI ring space helper. LWIS leaves imported DMA buffer names intact because ACK exposes the rename operation through a userspace ioctl. Check duplicate fence signals and legacy waiter wakeups.
* Check display flip timeouts under load. The public completion timeout helper replaces the donor's idle wait. Check the UWB test-mode HRP command separately from normal ranging.

* PCIe uses physical DMA mapping callbacks and the per-device MSI parent callback. Recheck DMA errors, interrupt affinity, wake and mask behavior on both WLAN and modem after suspend. Compare [ACK DesignWare](https://android.googlesource.com/kernel/common/+/9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0/drivers/pci/controller/dwc/pcie-designware-host.c) with the [GS101 implementation](https://android.googlesource.com/kernel/google-modules/raviole-device/+/17dda29efd643e915559ca0a9c777656e6cdcc8f/drivers/pci/controller/dwc/pcie-exynos-rc.c).
* Samsung SysMMU now supplies paging domains and a blocked PASID handler. Check domain allocation, detach and fault behavior for each DMA master. The [6.18 reference](https://android.googlesource.com/kernel/google-modules/raviole-device/+/17dda29efd643e915559ca0a9c777656e6cdcc8f/drivers/iommu/samsung-iommu.c) supplies the pattern. The [7.3 allocator](https://android.googlesource.com/kernel/common/+/9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0/mm/page_frag_cache.c) already allocates fragments in ascending order, so the CPIF path uses the returned fragment directly.
* V4L2 now uses extended controls and explicit queue locks. Test legacy and extended controls, simultaneous encode/decode and stream cancellation. See [ACK ioctl translation](https://android.googlesource.com/kernel/common/+/9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0/drivers/media/v4l2-core/v4l2-ioctl.c) and [file handles](https://android.googlesource.com/kernel/common/+/9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0/drivers/media/v4l2-core/v4l2-fh.c).
* The patch restores the donor clock-rate event and TCPM partner capability getter. The GS201 firmware lockup diagnostic uses a new restricted trace hook for BRK 0x801 before the normal fatal path in [arm64 debug handling](https://android.googlesource.com/kernel/common/+/9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0/arch/arm64/kernel/debug-monitors.c). These are local ACK changes. Test tracing, charging and crash reporting separately.
* [Google's GS101 BMS 6.18 tree](https://android.googlesource.com/kernel/google-modules/bms/+/958fc617b0e6d4f69197e9782413b1a41772ada3/) documents how GPIO setters report errors. Keep the donor's GS201 board wiring and power limits when adapting these callbacks.

## Source pins and scope

* [Donor 6.12-test](https://github.com/sidharthify/android_kernel_google_gs201/tree/0224ca015a5cb909aa479108ea2f0caf2af4f3fa) reports 6.12.93. GitHub HEAD and 6.12-test both resolved to 0224ca01. The 406 entries below cover the requested inclusive range. The review used the commit log, selected commit explanations and targeted source comparisons. Individual diffs were not all validated.
* [ACK android18-7.3](https://android.googlesource.com/kernel/common/+/9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0/Makefile) reports 7.3.2. This is the first build target. It retains the [Android extension point](https://android.googlesource.com/kernel/common/+/9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0/Kconfig) and [UFS hooks](https://android.googlesource.com/kernel/common/+/9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0/include/trace/hooks/ufshcd.h).
* [Linux v7.4](https://github.com/torvalds/linux/tree/87b69755cfd30f028f8f8822a7f1ea88036f7d88) is the second target. No android18-7.4 branch appeared in the [ACK refs](https://android.googlesource.com/kernel/common/+refs) checked. The optional 7.4 job remains an upstream comparison, without the ACK port. It cannot establish Android compatibility.
* The donor [root README](https://github.com/sidharthify/android_kernel_google_gs201/blob/0224ca015a5cb909aa479108ea2f0caf2af4f3fa/README.md) covers ACK contributions. The [SoC README](https://github.com/sidharthify/android_kernel_google_gs201/blob/0224ca015a5cb909aa479108ea2f0caf2af4f3fa/google-modules/soc/gs/README.md) describes Slider Bazel targets. Neither supplies a Panther 7.x build recipe. [Google's Pixel build guide](https://source.android.com/docs/setup/build/building-pixel-kernels) provides the stock baseline.

## How the donor reached 6.12

The first import sits on [an Android common commit](https://github.com/sidharthify/android_kernel_google_gs201/commit/e65d894191a4f781c98ca3fe40d147d058483419). The author selected a newer common base, brought forward Google drivers and restored Pantah-specific behavior. Replaying 406 commits onto ACK would duplicate imports and reproduce three later reverts. Use the final donor sources for board behavior and the history to understand dependencies. Numbers below refer to the linked ledger.

| Range | Evidence and implication for 7.3 |
| --- | --- |
| 1–24 | 4bcf4da imported [Google's 6.12 GS101 tree](https://android.googlesource.com/kernel/google-modules/raviole-device/+/a51d41a7af6c7c70de78b7ffdc78a5373b55959e/). Janeiro, GS201 GXP, GPS, fingerprint and touch came from seventeen. Keep Panther data and calibration when adapting shared code from [Google's 6.18 GS101 tree](https://android.googlesource.com/kernel/google-modules/raviole-device/+/17dda29efd643e915559ca0a9c777656e6cdcc8f/). |
| 25–52 | 5a8feec, 7098e8a, 93391be, 39d66dc and 08a6c51 establish the private symlink, prefixes, compiler flag, DT and in-tree Kbuild. a618a6d combines GKI, Cloudripper and Pantah configuration. 6aced1d adapts GS201-only thermal and platform APIs. 6913e10 initially defers several hooks and pKVM integration. |
| 53–119 | Bring up display, GPU, touch, PCIe and helpers together with their headers and Kconfig dependencies. 00cf8cb restores Pantah display settings and 9a5f849 defers DP. Check panel probe before treating a black screen as a kernel panic. 514b396 changes module names and 24d754a adds B0 IPOP. |
| 120–200 | BMS, device trees, Trusty, AoC and Wi-Fi evolve together. Compare charging, audio, camera, CPU topology and domain ordering with the running 6.1 board. |
| 201–275 | NFC, power mitigation, amps, UWB, PL330, GSA, modem and DMA isolation. 39cad1e and 2034778 pair S5300 code with Pantah DT. c9a0d04 describes a Panther test and power-domain problems without pKVM. Do not assume its passthrough policy is appropriate for production. |
| 276–385 | Runtime fixes, tuning, test-module changes, power and storage. Keep hardware fixes separate from scheduling and VM preferences. 40694ec reduces UFS observability. The final list still contains test modules, so regenerate it from actual outputs. |
| 386–406 | BigOcean, S2MPU resume, scheduler, Type-C charging and USB audio. 5d0ccfe changes task and runqueue storage and f9836ac exports a scheduler helper before 6597dd0 and c606320. 7cb4c80 and 83c2c0c form a core/driver pair. c547167, 29008f4 and 0224ca0 belong together. Copying google-modules alone misses core changes. |

## Running the ACK probe

The [workflow](../.github/workflows/panther74.yml) defaults to ACK on push to panther-7.4-bringup or manual dispatch. Leave upstream74 unchecked. For a local run use a clean Linux workspace with the donor google-modules directory fully materialized, symlinks intact and the tools listed in the workflow. For the commands below start in the full donor repository with no existing linux directory. The standalone CI repository checks out the pinned donor into donor/ separately.

```bash
set -euo pipefail
ack=9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0
mkdir -p logs
bash panther74/neutron-clang.sh toolchain | tee logs/toolchain.txt
export PATH="$PWD/toolchain/neutron-clang-06092026/bin:$PATH"
git init linux
git -C linux fetch --depth=1 --no-tags https://android.googlesource.com/kernel/common "$ack"
git -C linux checkout --detach "$ack"
cp -a google-modules linux/
ln -s . linux/private
cp arch/arm64/configs/gs201_defconfig linux/arch/arm64/configs/
bash panther74/apply-ack73.sh linux
test "$(make -s -C linux kernelversion)" = 7.3.2
bash panther74/probe.sh dt 2>&1 | tee logs/device-tree.log
bash panther74/probe.sh build 2>&1 | tee logs/build.log
```

1. [probe.sh](probe.sh) checks the [MP overlay](https://github.com/sidharthify/android_kernel_google_gs201/blob/0224ca015a5cb909aa479108ea2f0caf2af4f3fa/google-modules/soc/gs/arch/arm64/boot/dts/google/gs201-panther-mp.dtso) board ID 0x30406 and revision 0x10000. It applies it to A0, B0 and B0 v2 IPOP and checks the model. The Kbuild path also requests all three merged targets. Match the real bootloader selection before packaging.
2. ACK already sources Kconfig.ext. The [series](ack73/series) adds the module menu and build directory once. The script uses ACK's dtstree override and [DTC_INCLUDE support](https://android.googlesource.com/kernel/common/+/9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0/scripts/Makefile.dtbs). The donor config is a diagnostic seed. Compare logs/resolved.config and logs/config.diff with [ACK GKI](https://android.googlesource.com/kernel/common/+/9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0/arch/arm64/configs/gki_defconfig) and eventually extract a minimal Panther fragment. ACK supports [C Binder](https://android.googlesource.com/kernel/common/+/9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0/drivers/android/Kconfig) for this diagnostic build. Rust and the custom scheduler are deferred. This differs from GKI.
3. Compile UFS before Image and modules. The new [variant ops](https://android.googlesource.com/kernel/common/+/9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0/include/ufs/ufshcd.h) split negotiation from notification. The patch follows [Google's 6.18 implementation](https://android.googlesource.com/kernel/google-modules/raviole-device/+/17dda29efd643e915559ca0a9c777656e6cdcc8f/drivers/scsi/ufs/ufs-exynos.c). ACK passes scsi_cmnd to prepare, send, completion and PRDT callbacks. The patch uses scsi_cmd_priv, request tags and ufshcd_is_scsi_cmd as in [ACK core](https://android.googlesource.com/kernel/common/+/9ff79cbd9c74e63e98c10d0c6eaefcd6dcb31fd0/drivers/ufs/core/ufshcd.c). Verify encrypted I/O, calibration, error handling and suspend on hardware. Patch application alone proves none of these.
4. Treat the first compiler error per subsystem and each modpost unresolved symbol as separate work. Check the provider, config, export, namespace and prototype. Audit the donor core changes before enabling VH_SCHED, direct charging and USB offload. Keep DMA isolation, thermal protection and storage encryption under review. Preserve a working stock slot and collect serial or pstore logs before device experiments.

## Exit criteria before 7.4

* Save the resolved config, compiler versions, Module.symvers, modules.order, Image, DTBs and DTBOs for a reproducible ACK build. Current CI uploads diagnostics only. Confirm clock, PMU, ACPM, regulators, IOMMU and UFS probe. Require first-stage init, successful partition mounts, encrypted userdata unlock and adb. Record cold boot, reboot, suspend/resume, thermal and charging behavior.
* The [donor lists](https://github.com/sidharthify/android_kernel_google_gs201/tree/0224ca015a5cb909aa479108ea2f0caf2af4f3fa/build_config) contain 209 vendor_kernel_boot, 68 vendor_dlkm and 59 system_dlkm lines ending in .ko. These are inputs to reconcile, not a tested load order. For example vh_fs.ko is listed while VH_FS is off. Rebuild the modules, resolve dependencies with depmod and check early dependencies are present before DLKM mounts. [GS201 rules](https://android.googlesource.com/device/google/gs201/+/refs/heads/main/BoardConfig-common.mk) and [first-stage loading](https://source.android.com/docs/core/architecture/kernel/kernel-module-support) govern packaging. [KMI stability](https://source.android.com/docs/core/architecture/kernel/stable-kmi) does not span these kernel branches.
* Preserve the matching platform's boot layout, ramdisk fragments, DT selection and AVB metadata. Check boot, init_boot, vendor_boot, vendor_kernel_boot, dtbo and both DLKM partitions against the actual stock image set. A merged DT test file is not a flashable DTBO image. [Panther BoardConfig](https://android.googlesource.com/device/google/pantah/+/622430e7938576b7ba64ac1eab76f61991ed31b7/panther/BoardConfig.mk) and [generic boot layout](https://source.android.com/docs/core/architecture/partitions/generic-boot) document the split.
* Tag a known-good 7.3 build first. Recheck ACK refs for a 7.4 base. If only upstream exists, isolate the common-kernel delta against the matching 7.3 stable base and port the required Android hooks, data fields and exports separately from GS201. Upstream [7.4 Binder](https://github.com/torvalds/linux/blob/87b69755cfd30f028f8f8822a7f1ea88036f7d88/drivers/android/Kconfig) requires RUST=y and ANDROID_BINDER_IPC_RUST=y. Validate make LLVM=1 ARCH=arm64 rustavailable with [the pinned tool minima](https://github.com/torvalds/linux/blob/87b69755cfd30f028f8f8822a7f1ea88036f7d88/scripts/min-tool-version.sh). The 7.3 C Binder shortcut ends here. Repeat all gates against the same device and userspace.

## Inclusive donor ledger

Generated in Git reverse log order from 4bcf4da^..0224ca0. Each entry links to its source diff.

1. [4bcf4da4](https://github.com/sidharthify/android_kernel_google_gs201/commit/4bcf4da4fc35344adaf568cdd2efe8da74a22568) <code>google-modules: Import soc/gs from android16-6.12-gs101</code>
2. [754e5184](https://github.com/sidharthify/android_kernel_google_gs201/commit/754e5184bdfac050913fccaca9b4e73377ae9959) <code>google-modules: Import amplifiers from android16-6.12-gs101</code>
3. [f3f509de](https://github.com/sidharthify/android_kernel_google_gs201/commit/f3f509de54e734e62bcdcc02bf80b3aabae33212) <code>google-modules: Import aoc from android16-6.12-gs101</code>
4. [4cd31618](https://github.com/sidharthify/android_kernel_google_gs201/commit/4cd31618276315c9e29b8251769a09afad23bd60) <code>google-modules: Import aoc_ipc from android16-6.12-gs101</code>
5. [663d2616](https://github.com/sidharthify/android_kernel_google_gs201/commit/663d26169d4889efc0a8fc7663d03606c57d1149) <code>google-modules: Import bluetooth/broadcom from android16-6.12-gs101</code>
6. [77c474dd](https://github.com/sidharthify/android_kernel_google_gs201/commit/77c474dd2aee01d21303a5b5ac578875131d3233) <code>google-modules: Import bms from android16-6.12-gs101</code>
7. [532cc039](https://github.com/sidharthify/android_kernel_google_gs201/commit/532cc03903117ede61bcc217dcdbe1c96bd188d7) <code>google-modules: Import display from android16-6.12-gs101</code>
8. [180a0886](https://github.com/sidharthify/android_kernel_google_gs201/commit/180a0886c603776d6e6c8390e6654e7309848110) <code>google-modules: Import gpu from android16-6.12-gs101</code>
9. [4f9f09d0](https://github.com/sidharthify/android_kernel_google_gs201/commit/4f9f09d0dee97c85b26f07962a81c53050637471) <code>google-modules: Import lwis from android16-6.12-gs101</code>
10. [9e69595b](https://github.com/sidharthify/android_kernel_google_gs201/commit/9e69595b49a5c219c39d72a1c161365d4f37a56b) <code>google-modules: Import nfc from android16-6.12-gs101</code>
11. [d9b5b150](https://github.com/sidharthify/android_kernel_google_gs201/commit/d9b5b150496c4e9e90d16a7c1c3dde165c065b34) <code>google-modules: Import power/reset from android16-6.12-gs101</code>
12. [9e42b03c](https://github.com/sidharthify/android_kernel_google_gs201/commit/9e42b03c75bf4c00628cbd2b7371577a55f54441) <code>google-modules: Import power/mitigation from android16-6.12-gs101</code>
13. [c319b4b3](https://github.com/sidharthify/android_kernel_google_gs201/commit/c319b4b320aeedd3d7e057fa7d7c5124ce189cbe) <code>google-modules: Import touch/common from android16-6.12-gs101</code>
14. [b0951f37](https://github.com/sidharthify/android_kernel_google_gs201/commit/b0951f37352b7a020da2edd12abed3b2187ca53e) <code>google-modules: Import trusty from android16-6.12-gs101</code>
15. [71f56aae](https://github.com/sidharthify/android_kernel_google_gs201/commit/71f56aaef9fe0332bedba2e82b717ebd3958be42) <code>google-modules: Import uwb from android16-6.12-gs101</code>
16. [ec482b1f](https://github.com/sidharthify/android_kernel_google_gs201/commit/ec482b1f87fdd4751c9c1324285318b423c9f002) <code>google-modules: Import video/gchips from android16-6.12-gs101</code>
17. [29fe880f](https://github.com/sidharthify/android_kernel_google_gs201/commit/29fe880fc63aad308c74cff8ffb41a37a29fe0d8) <code>google-modules: Import wlan/bcm4389 from android16-6.12-gs101</code>
18. [80bbde2a](https://github.com/sidharthify/android_kernel_google_gs201/commit/80bbde2ab0a35eba8d9a663a545df3b61176e7ff) <code>google-modules: Import edgetpu/janeiro from seventeen</code>
19. [e6c9017c](https://github.com/sidharthify/android_kernel_google_gs201/commit/e6c9017cc388dcc1b7c579c4b65618e976861f20) <code>google-modules: Import gxp/gs201 from seventeen</code>
20. [a1ba68e9](https://github.com/sidharthify/android_kernel_google_gs201/commit/a1ba68e9d25dfdba1b2e95a3912c374b2acdc486) <code>google-modules: Import gps/broadcom from seventeen</code>
21. [1122ce93](https://github.com/sidharthify/android_kernel_google_gs201/commit/1122ce9398f868d8a9342baece8b436472301d33) <code>google-modules: Import fingerprint/goodix from seventeen</code>
22. [b87e13bc](https://github.com/sidharthify/android_kernel_google_gs201/commit/b87e13bcf17d96f00fc0df8c266be2bda210e348) <code>google-modules: Import touch/focaltech from seventeen</code>
23. [db93042a](https://github.com/sidharthify/android_kernel_google_gs201/commit/db93042ad7298dc9b57d537aeda60581da67c214) <code>google-modules: Import touch/synaptics from seventeen</code>
24. [37fcbd5c](https://github.com/sidharthify/android_kernel_google_gs201/commit/37fcbd5cc52575b418a49e1f1982127cb583e14c) <code>google-modules: gpu: Update mali_kbase to r54p3 from seventeen</code>
25. [b1c1da15](https://github.com/sidharthify/android_kernel_google_gs201/commit/b1c1da156b37cd12ed1b0dcabd509f481063093b) <code>kbuild: Build Image.lz4 and dtbs targets by default</code>
26. [92041278](https://github.com/sidharthify/android_kernel_google_gs201/commit/92041278a7a5b83be59a283ae1ee64e0446dc550) <code>kbuild: Implement support for KBUILD_OPTIONS</code>
27. [5a8feec2](https://github.com/sidharthify/android_kernel_google_gs201/commit/5a8feec2481e4098b1c66e1e02fc0d7b434655ff) <code>Add `private` symlink to root source directory</code>
28. [1b5173a4](https://github.com/sidharthify/android_kernel_google_gs201/commit/1b5173a44154a9b37ee70624cdbaa0b96b9368de) <code>Makefile: Force ARCH to be arm64</code>
29. [9fad5459](https://github.com/sidharthify/android_kernel_google_gs201/commit/9fad545951bdbfd6480205f129125e7036425d4f) <code>Makefile: Set KBUILD_OUTPUT to out by default</code>
30. [5d48e1f1](https://github.com/sidharthify/android_kernel_google_gs201/commit/5d48e1f1b9b91d15deff4ce424ceca6491d59ab8) <code>scripts: Don&#x27;t append &quot;+&quot; to localversion</code>
31. [7098e8ad](https://github.com/sidharthify/android_kernel_google_gs201/commit/7098e8add6ab8129d017c4cd23cc379d1f14666f) <code>kbuild: Define KCONFIG_EXT_{MODULES_}PREFIX and KCONFIG_SOC_GS_PREFIX</code>
32. [93391be5](https://github.com/sidharthify/android_kernel_google_gs201/commit/93391be5e85a89e0bca9f54a0390683e04483e39) <code>kbuild: Define __ANDROID_COMMON_KERNEL__ flag</code>
33. [39d66dcd](https://github.com/sidharthify/android_kernel_google_gs201/commit/39d66dcdcb5b3b74bf9434a7266750c9c6cac437) <code>kbuild: Integrate Google DTS compilation into the build</code>
34. [08a6c512](https://github.com/sidharthify/android_kernel_google_gs201/commit/08a6c512c59fb4a24b7d0748b2e87a8260f45efe) <code>google-modules: Integrate into the in-tree build</code>
35. [16fe7cb8](https://github.com/sidharthify/android_kernel_google_gs201/commit/16fe7cb80ea7947fbe0a012236770a2a26cabe73) <code>google-modules: audiometrics: force enable build</code>
36. [155ec011](https://github.com/sidharthify/android_kernel_google_gs201/commit/155ec011ec93a9aeff650116074a616f45eef10b) <code>google-modules: Fix include paths for in-tree builds</code>
37. [bdc39920](https://github.com/sidharthify/android_kernel_google_gs201/commit/bdc399204f8612276eb715def40d4a5c0d8d8946) <code>google-modules: soc/gs: Source the pantah module Kconfigs</code>
38. [a618a6de](https://github.com/sidharthify/android_kernel_google_gs201/commit/a618a6de1b8f13cd6833bd18e47b28399f5fb16d) <code>gs201_defconfig: Initial defconfig for 6.12</code>
39. [bdfff015](https://github.com/sidharthify/android_kernel_google_gs201/commit/bdfff015e95252123101f8c3fd5d2ebc16f26501) <code>google-modules: Fix include paths for in-tree builds</code>
40. [14a38c30](https://github.com/sidharthify/android_kernel_google_gs201/commit/14a38c30648c01f7a247fd4fad673956a3da1b93) <code>google-modules: Use $(src) as-is for 6.10+ kbuild</code>
41. [3cb03ed5](https://github.com/sidharthify/android_kernel_google_gs201/commit/3cb03ed5db2f9e64efd2181f48a2d812cc9541b1) <code>google-modules: gpu: Update common to r54p3 from seventeen</code>
42. [d9e0f72b](https://github.com/sidharthify/android_kernel_google_gs201/commit/d9e0f72b910236189f13661b182b9ac3fb726c9f) <code>google-modules: gpu: Update mali_pixel to r54p3 from seventeen</code>
43. [a98320b0](https://github.com/sidharthify/android_kernel_google_gs201/commit/a98320b0427e801bc77dfd7b1ada4ca3474f7554) <code>cs35l41: Fix include path for in-tree builds</code>
44. [1c94c9a5](https://github.com/sidharthify/android_kernel_google_gs201/commit/1c94c9a54ef809225ffb04c94bb35ae02450fe3d) <code>cs35l45: Fix include path for in-tree builds</code>
45. [0a411a80](https://github.com/sidharthify/android_kernel_google_gs201/commit/0a411a80c9fb67f448ba4b9ae64978c64030b579) <code>google-modules: edgetpu: janeiro: Port to Linux 6.12</code>
46. [6915c0ef](https://github.com/sidharthify/android_kernel_google_gs201/commit/6915c0ef6cef863629ff5d49b1caaa50c80530ad) <code>google-modules: gxp: gs201: Port to Linux 6.12</code>
47. [3de7bf94](https://github.com/sidharthify/android_kernel_google_gs201/commit/3de7bf949399a907bbca3ae9251ecac47318237b) <code>google-modules: gps: broadcom: Port to Linux 6.12</code>
48. [1a713b03](https://github.com/sidharthify/android_kernel_google_gs201/commit/1a713b0312a385daa17560df48650ff54dc90fd0) <code>google-modules: fingerprint: goodix: Port to Linux 6.12</code>
49. [f8f97a94](https://github.com/sidharthify/android_kernel_google_gs201/commit/f8f97a94ce959a62a89c37c5c91698368a244adf) <code>google-modules: touch: synaptics: Port to Linux 6.12</code>
50. [2a7e9106](https://github.com/sidharthify/android_kernel_google_gs201/commit/2a7e910643969bbb6f1783799a1e673b645d23be) <code>google-modules: gpu: mali_kbase: Use kstrtobool()</code>
51. [6aced1d4](https://github.com/sidharthify/android_kernel_google_gs201/commit/6aced1d47459f6501eaf9cb67cbb82cd36b5c78c) <code>google-modules: soc/gs: Port gs201 drivers to Linux 6.12</code>
52. [6913e103](https://github.com/sidharthify/android_kernel_google_gs201/commit/6913e103d5183277d5008f745a0802c6b429c48c) <code>gs201_defconfig: Drop unported vendor hooks and pKVM S2MPU</code>
53. [f52ca45c](https://github.com/sidharthify/android_kernel_google_gs201/commit/f52ca45cd6605c89c250bcf1d69328aba0e2366b) <code>google-modules: gpu: mali_pixel: Use $(src) as-is for 6.10+ kbuild</code>
54. [836a127f](https://github.com/sidharthify/android_kernel_google_gs201/commit/836a127f3ab4f0c048e0ab8560ac4b66216d6d3d) <code>google-modules: gpu: mali_pixel: Skip the meminfo provider on 6.12</code>
55. [22cfd98b](https://github.com/sidharthify/android_kernel_google_gs201/commit/22cfd98b2103c3e150fb4899f74ceba835484e6f) <code>google-modules: gpu: treewide: comply with platform_driver::remove() returning void (v6.11 compatibility)</code>
56. [7b493ab3](https://github.com/sidharthify/android_kernel_google_gs201/commit/7b493ab3f7db69198a67f992a681b40a1f5abf58) <code>google-modules: touch: Use the 6.12 display uapi include path</code>
57. [b53d0518](https://github.com/sidharthify/android_kernel_google_gs201/commit/b53d0518a73f55efc0d0a9db690aed8ad6764554) <code>google-modules: gxp: gs201: Skip coherent fabric QoS without BCI/DSU classes</code>
58. [f068dba1](https://github.com/sidharthify/android_kernel_google_gs201/commit/f068dba1470a4c5c1a63b3b25721905ce725355b) <code>google-modules: edgetpu: janeiro: Use gs_tmu.h for the TMU pause callback</code>
59. [95d3f94b](https://github.com/sidharthify/android_kernel_google_gs201/commit/95d3f94bd9d1ec47c7689863e03c38aa8e4120e9) <code>google-modules: power/mitigation: Fix thermal_core.h include for in-tree builds</code>
60. [4ec54006](https://github.com/sidharthify/android_kernel_google_gs201/commit/4ec540062bf219cc6bdffd1d7e3b582286000c21) <code>google-modules: soc/gs: usb: gadget: Add drivers/usb to the include path</code>
61. [5edf933c](https://github.com/sidharthify/android_kernel_google_gs201/commit/5edf933c51ed4fd1abd76a39c8d57965b1e7f96c) <code>google-modules: lwis: Pass thread names to kthread_run() as arguments</code>
62. [18c60dfa](https://github.com/sidharthify/android_kernel_google_gs201/commit/18c60dfad8b4bc87917f6e27e2a135adc1c7ab3c) <code>google-modules: wlan: bcm4389: Avoid clashing with MAC_ADDR_STR_LEN</code>
63. [a1c2d73f](https://github.com/sidharthify/android_kernel_google_gs201/commit/a1c2d73f422d713deda850bce015a4536bf70714) <code>google-modules: gxp: gs201: Fix the IOMMU fault message</code>
64. [15c82f04](https://github.com/sidharthify/android_kernel_google_gs201/commit/15c82f04576b159b9b34e5e958bcf3842c9b3797) <code>google-modules: Make the remaining remove callbacks return void</code>
65. [22d052f4](https://github.com/sidharthify/android_kernel_google_gs201/commit/22d052f49ccbae673aaa947af0d7a1d9c52ebc3e) <code>google-modules: touch: Use data_flex for touch offload heatmaps</code>
66. [9b3c3089](https://github.com/sidharthify/android_kernel_google_gs201/commit/9b3c3089661b1c2b731451b8bd212101eea786e1) <code>google-modules: touch: focaltech: Port to Linux 6.12</code>
67. [b252f5ac](https://github.com/sidharthify/android_kernel_google_gs201/commit/b252f5ac4392c2acd0fd00606eebd2450babc39b) <code>google-modules: touch: synaptics: Include linux/pinctrl/consumer.h</code>
68. [fc232cea](https://github.com/sidharthify/android_kernel_google_gs201/commit/fc232ceab48ba3fe1e8812498a1f0b3a330d62b9) <code>google-modules: Stop building cs35l45</code>
69. [e15d90b3](https://github.com/sidharthify/android_kernel_google_gs201/commit/e15d90b3a413b64c0cf08f42e897cae5dbe01ca3) <code>gs201_defconfig: Use the pantah bcm47765 GPS driver only</code>
70. [2deb7c41](https://github.com/sidharthify/android_kernel_google_gs201/commit/2deb7c414ad634c443af8b84ebe4178d378d835f) <code>google-modules: touch: common: Let pantah touch drivers use the helpers</code>
71. [db49127f](https://github.com/sidharthify/android_kernel_google_gs201/commit/db49127f50c844f47da7a4bde10978d74e5aaba5) <code>google-modules: soc/gs: pci: Fix the GS201 PCIe CAL dependency</code>
72. [6aa5abb1](https://github.com/sidharthify/android_kernel_google_gs201/commit/6aa5abb1f02f911597386e80cffcc514a37e3362) <code>gs201_defconfig: Enable the pantah PCIe CAL and touch helpers, drop ETR</code>
73. [e157e824](https://github.com/sidharthify/android_kernel_google_gs201/commit/e157e824ad552e1d5bcd5a9804141483a74bf789) <code>build: Add module lists for building with make</code>
74. [f8a6399c](https://github.com/sidharthify/android_kernel_google_gs201/commit/f8a6399c4bd7e0a7a377c988dbd56afc0e237b87) <code>build_config: Remove unwanted modules from module lists</code>
75. [bebbcb3b](https://github.com/sidharthify/android_kernel_google_gs201/commit/bebbcb3bc85fe1f12d447e6e97077a00029a8f88) <code>google-modules: gxp: Build gcip as a standalone module</code>
76. [7b40ed53](https://github.com/sidharthify/android_kernel_google_gs201/commit/7b40ed535161dc00ae5adeb43b27655cb79806db) <code>kernel: Disable CONFIG_SCSI_UFS_PIXEL_FIPS140</code>
77. [3e101b9a](https://github.com/sidharthify/android_kernel_google_gs201/commit/3e101b9ada81432f2ae3befa560ee2d75879baeb) <code>google-modules: touch: common: Update to the pantah version from seventeen</code>
78. [80083edc](https://github.com/sidharthify/android_kernel_google_gs201/commit/80083edc6fc1ba4ccf25727bfd865eaa2da4789f) <code>google-modules: touch: common: treewide: class_create() has changed in 6.4</code>
79. [360016e0](https://github.com/sidharthify/android_kernel_google_gs201/commit/360016e09d3974daebd9c202833b7a02400e3904) <code>google-modules: touch: common: touch_offload: replace 1-element array with flexible array for TouchOffloadData{1,2}d</code>
80. [89ca5204](https://github.com/sidharthify/android_kernel_google_gs201/commit/89ca520403693f834b5d8d68f14bbe0d14687f7d) <code>google-modules: touch: common: fix build error due to the removal of V4L2_DEVICE_NAME_SIZE</code>
81. [04cbb874](https://github.com/sidharthify/android_kernel_google_gs201/commit/04cbb87422ac46477f95431533ce8ff0be6fe5f2) <code>google-modules: touch: common: treewide: replace strlcpy() with strscpy() (v6.8 compatibility)</code>
82. [b15bb865](https://github.com/sidharthify/android_kernel_google_gs201/commit/b15bb8652743e408c39c97040f394eab37777473) <code>google-modules: touch: common: heatmap: min_buffers_needed has been renamed (v6.8 compatibility)</code>
83. [30435594](https://github.com/sidharthify/android_kernel_google_gs201/commit/304355948f8537beded800dd7c11ee02c0725c49) <code>google-modules: touch: common: build: deal with upstream&#x27;s -Wextra (v6.8 compatibility)</code>
84. [826f9252](https://github.com/sidharthify/android_kernel_google_gs201/commit/826f92521999a26ab0a7a8f004d8e0449d03e8b2) <code>google-modules: touch: common: treewide: fix $(srctree)/$(src)/ becomes $(src) (v6.10 compatibility)</code>
85. [26dd2c5e](https://github.com/sidharthify/android_kernel_google_gs201/commit/26dd2c5e613bd40fa58ca8fca191864d5a194633) <code>google-modules: touch: common: comply with platform_driver::remove() returning void (v6.11 compatibility)</code>
86. [f6945c57](https://github.com/sidharthify/android_kernel_google_gs201/commit/f6945c57cc82061add849782c0feeabf0d2c10a1) <code>google-modules: touch: common: fix flags in gpio_request() (v6.12 prep)</code>
87. [ebafa015](https://github.com/sidharthify/android_kernel_google_gs201/commit/ebafa0159382783247dc1d92422ca91f4550a85f) <code>google-modules: touch: common: Port the pantah additions to Linux 6.12</code>
88. [3638d4b5](https://github.com/sidharthify/android_kernel_google_gs201/commit/3638d4b5bb045d08817c7fa68c31ed6b97c759a0) <code>google-modules: display: Update to the pantah version from seventeen</code>
89. [4859c12c](https://github.com/sidharthify/android_kernel_google_gs201/commit/4859c12c3c8a7b9ba680ff5f8c40d429b5e82e5a) <code>Revert &quot;google-modules: touch: Use the 6.12 display uapi include path&quot;</code>
90. [5342d23e](https://github.com/sidharthify/android_kernel_google_gs201/commit/5342d23e40ee7701081f7fd5a12ec45a7b78fdab) <code>google-modules: display: drm: samsung: add missing pinctrl headers (compile against v6.2 kernel)</code>
91. [b325f3ed](https://github.com/sidharthify/android_kernel_google_gs201/commit/b325f3ed7be2fbbfaa87eaab8280ea785aa5357e) <code>google-modules: display: treewide: class_create() has changed in 6.4</code>
92. [b80b5afc](https://github.com/sidharthify/android_kernel_google_gs201/commit/b80b5afca7a6bde6754cc1b723d90803fe7c1eba) <code>google-modules: display: drm: samsung: Clear fd/handle callbacks in struct drm_driver</code>
93. [520b7a30](https://github.com/sidharthify/android_kernel_google_gs201/commit/520b7a30b267c903a1e35b4a29772c37512c932f) <code>google-modules: display: treewide: replace strlcpy() with strscpy() (v6.8 compatibility)</code>
94. [93dfbb03](https://github.com/sidharthify/android_kernel_google_gs201/commit/93dfbb037581a86b90640f2cb8631f569ad871dc) <code>google-modules: display: drm: samsung: use iommu_set_fault_handler for logging purposes (v6.9 preparation)</code>
95. [74cc7cad](https://github.com/sidharthify/android_kernel_google_gs201/commit/74cc7cadf7c2e2cd140dc613d7a09928021abc6d) <code>google-modules: display: GKI: Adapt to upstream dma-buf locking changes</code>
96. [c7741aa7](https://github.com/sidharthify/android_kernel_google_gs201/commit/c7741aa782274e29b629c6d6843ee1c764456372) <code>google-modules: display: drm/exynos: switch from drm_debug_printer() to device specific drm_dbg_printer() (v6.9 compatibility)</code>
97. [e68d2a18](https://github.com/sidharthify/android_kernel_google_gs201/commit/e68d2a1852e29c1680e19836b215dafce1089732) <code>google-modules: display: drm: samsung: panel: fix build with missing debugfs includes (v6.10 preparation)</code>
98. [7c98731a](https://github.com/sidharthify/android_kernel_google_gs201/commit/7c98731a15331c5e06335a993011eafbe2da3144) <code>google-modules: display: treewide: fix $(srctree)/$(src)/ becomes $(src) (v6.10 compatibility)</code>
99. [ed181947](https://github.com/sidharthify/android_kernel_google_gs201/commit/ed1819473c246634a7334d47e82f49fe07cac6d0) <code>google-modules: display: treewide: remove second parameter of __assign_str() (v6.10 compatibility)</code>
100. [9ca6392f](https://github.com/sidharthify/android_kernel_google_gs201/commit/9ca6392fb0d501dd6293f349dc728163da37310e) <code>google-modules: display: treewide: add missing vmalloc.h include (v6.10 preparation)</code>
101. [6df3856f](https://github.com/sidharthify/android_kernel_google_gs201/commit/6df3856fc787b7d39f512523c54877c6c2e5e1c3) <code>google-modules: display: exynos_drm_*: comply with platform_driver::remove() returning void (v6.11 compatibility)</code>
102. [ee20eded](https://github.com/sidharthify/android_kernel_google_gs201/commit/ee20eded8785927d56c788589391ceeca9b11f40) <code>google-modules: display: drm: exynos_drm_decon: remove 2 args for of_property_for_each_u32() (v6.11 compat)</code>
103. [8c698ba9](https://github.com/sidharthify/android_kernel_google_gs201/commit/8c698ba970c15a99a8ef4e549ec808a244262554) <code>google-modules: display: drm: samsung: FMODE_UNSIGNED_OFFSET has moved to fop_flags (v6.12 compat)</code>
104. [4046b264](https://github.com/sidharthify/android_kernel_google_gs201/commit/4046b264ab7d13fbca1d14d8b5e3bee125f2edc8) <code>google-modules: display: drm: samsung: dsim: asm/unaligned.h has moved to linux/unaligned.h (v6.12 prep)</code>
105. [3ba1a3f9](https://github.com/sidharthify/android_kernel_google_gs201/commit/3ba1a3f923d6a44dba841ef0dedbeb727028549c) <code>google-modules: Build the pantah display driver</code>
106. [00cf8cb2](https://github.com/sidharthify/android_kernel_google_gs201/commit/00cf8cb2a191762f1d55f75fd4fb1d1515ce46dd) <code>gs201_defconfig: Configure the pantah display driver like on 6.1</code>
107. [9687c142](https://github.com/sidharthify/android_kernel_google_gs201/commit/9687c142da8c451e7b78bd13f45adf153d26a815) <code>google-modules: soc/gs: bts: Add the urgent latency stubs from seventeen</code>
108. [7a7481c2](https://github.com/sidharthify/android_kernel_google_gs201/commit/7a7481c2cf494b943a3fa9346e81bc7956420d10) <code>google-modules: soc/gs: tty: Add exynos_uart_console_enabled() from seventeen</code>
109. [75cb04b2](https://github.com/sidharthify/android_kernel_google_gs201/commit/75cb04b23eb7dc9e5769028855e06df4c8f4de77) <code>google-modules: display: Port the pantah additions to Linux 6.12</code>
110. [9a5f849b](https://github.com/sidharthify/android_kernel_google_gs201/commit/9a5f849bb8b90da1bcc71762872d767c319a6a3f) <code>gs201_defconfig: Disable the Samsung DP driver for now</code>
111. [985d6aef](https://github.com/sidharthify/android_kernel_google_gs201/commit/985d6aefaa9af0c10461b3271e71fda9897fb47e) <code>scripts: Makefile.btf: Pass --skip_encoding_btf_vars for pahole &lt;= 1.25</code>
112. [c337a196](https://github.com/sidharthify/android_kernel_google_gs201/commit/c337a19659b716fcf50e7daef8f5816464794b01) <code>google-modules: soc/gs: tty: Use uart_console_registered() on Linux 6.12</code>
113. [658fc7a6](https://github.com/sidharthify/android_kernel_google_gs201/commit/658fc7a65d5f48a2bc8be420e93da3ee4015c2e7) <code>google-modules: display: samsung: Fix in-tree include paths</code>
114. [514b3966](https://github.com/sidharthify/android_kernel_google_gs201/commit/514b3966de1b899dbe7510ed381d5f703626f9e1) <code>build_config: Update module names for Linux 6.12</code>
115. [24d754ad](https://github.com/sidharthify/android_kernel_google_gs201/commit/24d754ad9f452f76f920ce87fb3cde0a09c621d6) <code>google-modules: soc/gs: dts: Build the gs201 B0 IPOP base dtb</code>
116. [3520457f](https://github.com/sidharthify/android_kernel_google_gs201/commit/3520457fa9a1eb479fcc552f2ed3b09d6b72ffff) <code>google-modules: soc/gs: dts: Use the pixel reboot node like on 6.1</code>
117. [d55fb440](https://github.com/sidharthify/android_kernel_google_gs201/commit/d55fb4402be7b154785c68468f89d7496d498543) <code>google-modules: soc/gs: dts: Sync the gs201 GPS node with 6.1</code>
118. [35682e9c](https://github.com/sidharthify/android_kernel_google_gs201/commit/35682e9c8e3a2147a4ade19ca42a088d6f73c0d2) <code>google-modules: soc/gs: dts: Sync gs201 haptics config with 6.1</code>
119. [3bb626f7](https://github.com/sidharthify/android_kernel_google_gs201/commit/3bb626f777a56e066d2a2820d85beada8c68bbb7) <code>google-modules: soc/gs: dts: Sync pantah battery and BCL with 6.1</code>
120. [b0fbc282](https://github.com/sidharthify/android_kernel_google_gs201/commit/b0fbc2825d3ec095ebf5d704a59fa635545ebd61) <code>google-modules: bms: Update to the pantah version from seventeen</code>
121. [6ba1401d](https://github.com/sidharthify/android_kernel_google_gs201/commit/6ba1401d32a13f559c3cc52de236af6c87a90eef) <code>google-modules: bms: treewide: class_create() has changed in 6.4</code>
122. [180f6ab1](https://github.com/sidharthify/android_kernel_google_gs201/commit/180f6ab1c605605851958bd1e643dcfc4cbe5269) <code>google-modules: bms: thermal: switch to thermal_tripless_zone_device_register() (v6.6 update)</code>
123. [b8592158](https://github.com/sidharthify/android_kernel_google_gs201/commit/b859215818183cefab119fb6c14e6fa72c01705b) <code>google-modules: bms: treewide: replace strlcpy() with strscpy() (v6.8 compatibility)</code>
124. [7e48d72e](https://github.com/sidharthify/android_kernel_google_gs201/commit/7e48d72e73e6f887f8a36dc3d7816ef62b1f5450) <code>google-modules: bms: google_battery: use the thermal zone &#x27;devdata&#x27; accessor (v6.10 preparation)</code>
125. [adf43a1b](https://github.com/sidharthify/android_kernel_google_gs201/commit/adf43a1bf0d1638c519f6a67c86cc119e24e915a) <code>google-modules: bms: ln8411_driver: use the thermal zone &#x27;devdata&#x27; accessor (v6.10 preparation)</code>
126. [2decdf30](https://github.com/sidharthify/android_kernel_google_gs201/commit/2decdf30b263b5ef4f0e7a130323658e6abd760b) <code>google-modules: bms: pca9468_charger: use the thermal zone &#x27;devdata&#x27; accessor (v6.10 preparation)</code>
127. [0c6f0fc5](https://github.com/sidharthify/android_kernel_google_gs201/commit/0c6f0fc5ba53ae47cf61750eb1cd7a744c780a81) <code>google-modules: bms: bms: remove I2C_CLASS_SPD (v6.10 preparation)</code>
128. [2058906a](https://github.com/sidharthify/android_kernel_google_gs201/commit/2058906a587dd4fe431caf1e6fb8a657ac607e3f) <code>google-modules: bms: treewide: comply with platform_driver::remove() returning void (v6.11 compatibility)</code>
129. [a98dbafc](https://github.com/sidharthify/android_kernel_google_gs201/commit/a98dbafc039564623d9cde4c6a5c8705099e52e3) <code>google-modules: bms: ln8411_driver: use GPIO_LINE_DIRECTION_* as appropriate (v6.12 prep)</code>
130. [053c4150](https://github.com/sidharthify/android_kernel_google_gs201/commit/053c41504db5b2cf409882db43c21851576de9fd) <code>google-modules: bms: max20339: use GPIO_LINE_DIRECTION_* as appropriate (v6.12 prep)</code>
131. [c775a272](https://github.com/sidharthify/android_kernel_google_gs201/commit/c775a272b653c363b30df46b944fac8a5dd3b651) <code>google-modules: bms: max77759_charger: use GPIO_LINE_DIRECTION_* as appropriate (v6.12 prep)</code>
132. [42121226](https://github.com/sidharthify/android_kernel_google_gs201/commit/42121226063c200e0a7bafe1cad43bffb17c1c3d) <code>google-modules: bms: max77779_charger: use GPIO_LINE_DIRECTION_* as appropriate (v6.12 prep)</code>
133. [7208bb43](https://github.com/sidharthify/android_kernel_google_gs201/commit/7208bb43534daaffb3583b1260645b0404a08baa) <code>google-modules: bms: p9221_charger: use GPIO_LINE_DIRECTION_* as appropriate (v6.12 prep)</code>
134. [6e8f34e0](https://github.com/sidharthify/android_kernel_google_gs201/commit/6e8f34e063e45a18034c376ec704926cce0cf954) <code>google-modules: bms: rt9471_charger: use GPIO_LINE_DIRECTION_* as appropriate (v6.12 prep)</code>
135. [27c5b701](https://github.com/sidharthify/android_kernel_google_gs201/commit/27c5b70166f3fa1b12de1cd6d3bbbbb560cb34e1) <code>google-modules: bms: rt9471_charger: fix flags in gpio_request() (v6.12 prep)</code>
136. [4cebc187](https://github.com/sidharthify/android_kernel_google_gs201/commit/4cebc1878d908efc9f0a07f18972e835f68b29fd) <code>google-modules: bms: max77729_pmic: fix confusion around max77759-gpio direction (v6.12 prep)</code>
137. [2ecbadee](https://github.com/sidharthify/android_kernel_google_gs201/commit/2ecbadee4a9824babe0a80803f38aecc5f7a0bf7) <code>google-modules: bms: thermal: switch to thermal_tripless_zone_device_register() (v6.6 update)</code>
138. [a3cdf6f3](https://github.com/sidharthify/android_kernel_google_gs201/commit/a3cdf6f3522b4788abd01b0b40652a87d53b8b65) <code>google-modules: bms: google_cpm: usb_types is a bitmask now (v6.12 compat)</code>
139. [0defbff3](https://github.com/sidharthify/android_kernel_google_gs201/commit/0defbff3aeeffaf035dc9bb920a767acdf626da3) <code>google-modules: bms: treewide: no_llseek() is about to go away (v6.12 prep)</code>
140. [8c6ba915](https://github.com/sidharthify/android_kernel_google_gs201/commit/8c6ba9151bdef62552f4344da203bf1955cc8e1d) <code>google-modules: bms: google_dual_batt_gauge: use type safe max() macro (v6.11 preparation)</code>
141. [457b734b](https://github.com/sidharthify/android_kernel_google_gs201/commit/457b734b19781be305c8ee4373f50c5cf2b4dbad) <code>google-modules: bms: i2c: convert to struct i2c_driver::probe_new() (prepare for v6.3 kernel)</code>
142. [9f38197f](https://github.com/sidharthify/android_kernel_google_gs201/commit/9f38197fbb92f2ae8d339095d101eea23e954961) <code>google-modules: bms: i2c: switch back to use struct i2c_driver&#x27;s .probe() (prepare for v6.6 kernel)</code>
143. [106bf742](https://github.com/sidharthify/android_kernel_google_gs201/commit/106bf7421c0bda6cbbc3d765cbc56d4bcc709b1f) <code>google-modules: bms: i2c: update .probe() for v6.3 kernel</code>
144. [f42d3c69](https://github.com/sidharthify/android_kernel_google_gs201/commit/f42d3c699d02ae570a08e98514e101ec655b5d39) <code>google-modules: bms: Update to fwnode instead of of_node</code>
145. [6f625bb9](https://github.com/sidharthify/android_kernel_google_gs201/commit/6f625bb9058de480d368bb80c1f211cb2b3d8c11) <code>google-modules: bms: rt9471_charger: use gpiochip fwnode instead of obsolete of_node</code>
146. [c1f8d542](https://github.com/sidharthify/android_kernel_google_gs201/commit/c1f8d542eaeb37e8f3fda1664fd01d53868ae39b) <code>google-modules: bms: Port the pantah additions to Linux 6.12</code>
147. [4200b219](https://github.com/sidharthify/android_kernel_google_gs201/commit/4200b2196eb473f1b6f33bdfb210fd6efe4bdfc9) <code>google-modules: soc/gs: dts: Sync pantah charging nodes with 6.1</code>
148. [79b47aa0](https://github.com/sidharthify/android_kernel_google_gs201/commit/79b47aa04a59877eada931a6e43c646084ed0a44) <code>google-modules: soc/gs: dts: Sync pantah SPI touch and UWB with 6.1</code>
149. [bb27ed12](https://github.com/sidharthify/android_kernel_google_gs201/commit/bb27ed12c1ca7132b3b294dd519c7590821bcac0) <code>google-modules: soc/gs: dts: Sync pantah audio with 6.1</code>
150. [d4aad519](https://github.com/sidharthify/android_kernel_google_gs201/commit/d4aad519db37c260285f30e0d69962d147eee991) <code>google-modules: soc/gs: dts: Add the fps touch handler node from 6.1</code>
151. [b36dd2ed](https://github.com/sidharthify/android_kernel_google_gs201/commit/b36dd2edc5a91d63fbb25bfdc04b8aafc8813472) <code>google-modules: soc/gs: dts: Sync pantah camera nodes with 6.1</code>
152. [2ed22679](https://github.com/sidharthify/android_kernel_google_gs201/commit/2ed2267986501b8af1b10ccd73dd8673f840af50) <code>google-modules: soc/gs: dts: Sync the remaining pantah board nodes with 6.1</code>
153. [74dce12d](https://github.com/sidharthify/android_kernel_google_gs201/commit/74dce12dd6496a7db6b2bc25e73185d0c12c76d7) <code>google-modules: soc/gs: dts: Sync gs201 gxp and gpu nodes with 6.1</code>
154. [22ea07f5](https://github.com/sidharthify/android_kernel_google_gs201/commit/22ea07f56b92ef0a6ded7345da4208e6e49bfa2a) <code>google-modules: soc/gs: dts: Sync small gs201 SoC node differences with 6.1</code>
155. [b1037ebb](https://github.com/sidharthify/android_kernel_google_gs201/commit/b1037ebb9bfa6e801de87f5e0a024b0cc1fa762c) <code>google-modules: soc/gs: dts: Order gs201 power domains like on 6.1</code>
156. [cf4c1cc3](https://github.com/sidharthify/android_kernel_google_gs201/commit/cf4c1cc3af7d23fdc7870f10e7680b84b5883270) <code>google-modules: soc/gs: dts: Sync the gs201 CPU topology with 6.1</code>
157. [0973f7f2](https://github.com/sidharthify/android_kernel_google_gs201/commit/0973f7f26d244e0de24bf971a5662d783ea86249) <code>google-modules: soc/gs: dts: Sync gs201.dtsi with 6.1 where it applies</code>
158. [f2e4a171](https://github.com/sidharthify/android_kernel_google_gs201/commit/f2e4a1711f66f26a6ed86ac15ab7764f4a28bfbb) <code>google-modules: trusty: Update to the pantah version from seventeen</code>
159. [f8e8471c](https://github.com/sidharthify/android_kernel_google_gs201/commit/f8e8471c213da0b8694e48c96af088dc64209f6f) <code>google-modules: trusty: class_create has changed in 6.4</code>
160. [38ccd2ee](https://github.com/sidharthify/android_kernel_google_gs201/commit/38ccd2ee7a8247e5ff3247800fdf0a7cbc203d89) <code>google-modules: trusty: GKI: Adapt to upstream dma-buf locking changes</code>
161. [55a50e6d](https://github.com/sidharthify/android_kernel_google_gs201/commit/55a50e6d76c35e6baad8c7dfbf437351f6143a3c) <code>google-modules: trusty: treewide: add missing vmalloc.h include (v6.10 preparation)</code>
162. [a60a687e](https://github.com/sidharthify/android_kernel_google_gs201/commit/a60a687e809737e4a6940963ea32baf84d4b2b83) <code>google-modules: trusty: treewide: fix $(srctree)/$(src)/ becomes $(src) (v6.10 compatibility)</code>
163. [ecfd315e](https://github.com/sidharthify/android_kernel_google_gs201/commit/ecfd315eab0f0430938e83412f90acbd4373ecc0) <code>google-modules: trusty: treewide: remove second parameter of __assign_str() (v6.10 compatibility)</code>
164. [98790ea3](https://github.com/sidharthify/android_kernel_google_gs201/commit/98790ea37d56c978a13f87caff928072538184ab) <code>google-modules: trusty: virtio: comply with find_vqs() new parameters (v6.11 compatibility)</code>
165. [98fed6f8](https://github.com/sidharthify/android_kernel_google_gs201/commit/98fed6f883a953d2be4dcbbfd5b45c39f435d310) <code>google-modules: trusty: treewide: comply with platform_driver::remove() returning void (v6.11 compatibility)</code>
166. [0afb33f8](https://github.com/sidharthify/android_kernel_google_gs201/commit/0afb33f89d6e3e6d94e262b91c578f729347d26f) <code>google-modules: trusty: virtio: implement (empty) dma_map_ops::unmap_page (v6.12 prep)</code>
167. [45673e15](https://github.com/sidharthify/android_kernel_google_gs201/commit/45673e152f03616e6fcc9bcef63a7610121b29bf) <code>google-modules: trusty: kbuild: this depends on ARCH_HAS_DMA_OPS (v6.12 compat)</code>
168. [5ac4447b](https://github.com/sidharthify/android_kernel_google_gs201/commit/5ac4447b2e3c17ba9fb36cdade4ac8a64d65b500) <code>google-modules: aoc: Update to the pantah version from seventeen</code>
169. [296e4400](https://github.com/sidharthify/android_kernel_google_gs201/commit/296e4400d00a03a202a1a0c90962f84f046e97c8) <code>google-modules: aoc: struct class.devnode() takes a const * (compile against v6.2 kernel)</code>
170. [eb371d08](https://github.com/sidharthify/android_kernel_google_gs201/commit/eb371d089f9a057a2d67b7a83484b51dc6a52ccc) <code>google-modules: aoc: class_create() has changed in 6.4</code>
171. [b2e7344a](https://github.com/sidharthify/android_kernel_google_gs201/commit/b2e7344a0bdad1cf226913551e50d33cd624147d) <code>google-modules: aoc: treewide: convert asoc_xxx() to snd_soc_xxx() (v6.7 compatibility)</code>
172. [ec1a3657](https://github.com/sidharthify/android_kernel_google_gs201/commit/ec1a3657a372ce347442b326d45abf86472c357e) <code>google-modules: aoc: treewide: replace strlcpy() with strscpy() (v6.8 compatibility)</code>
173. [9893c54d](https://github.com/sidharthify/android_kernel_google_gs201/commit/9893c54d22766030b240e6a8be28cf391b76caab) <code>google-modules: aoc: remove duplicated iommu debug data (v6.9 preparation)</code>
174. [51996446](https://github.com/sidharthify/android_kernel_google_gs201/commit/51996446546ccebfd1aae0c1efb065cd1d3ce032) <code>google-modules: aoc: samsung_heap: align the types of fd_flags and heap_flags (v6.11 compatibility)</code>
175. [be851848](https://github.com/sidharthify/android_kernel_google_gs201/commit/be851848ba7644a186fa4ab4341f6faa31a6abbc) <code>google-modules: aoc: treewide: comply with platform_driver::remove() returning void (v6.11 compatibility)</code>
176. [e4d1738e](https://github.com/sidharthify/android_kernel_google_gs201/commit/e4d1738e85d3115059484f6f68d63c35eaef6ee8) <code>google-modules: aoc: make the match() callback take a const * (v6.11 compat)</code>
177. [575d862d](https://github.com/sidharthify/android_kernel_google_gs201/commit/575d862d106efcee62ba9bfea74c5eb1a1153a21) <code>google-modules: aoc: aoc/alsa: remove bespoke trigger DT parsing (v6.12 prep)</code>
178. [b66f2149](https://github.com/sidharthify/android_kernel_google_gs201/commit/b66f2149d4dd53f6f38eaa2b5f29fc1132fb448a) <code>google-modules: aoc: remove obsolete of_node and set fwnode</code>
179. [86d0db8a](https://github.com/sidharthify/android_kernel_google_gs201/commit/86d0db8a6217022f18b33d3b43137656c00e18ed) <code>google-modules: aoc: iommu_map() and friends take a gfp argument now</code>
180. [9bea695b](https://github.com/sidharthify/android_kernel_google_gs201/commit/9bea695b60581925592c1f4eed4ecaa0c248490a) <code>google-modules: aoc: aoc/alsa: comply with snd_soc_of_get_dai_name() v6.5 parameters list</code>
181. [9cc67c35](https://github.com/sidharthify/android_kernel_google_gs201/commit/9cc67c356ff2a8cb711a3b6b6334b54e38abc25a) <code>google-modules: aoc: treewide: convert to generic PCM copy ops</code>
182. [1ab81cde](https://github.com/sidharthify/android_kernel_google_gs201/commit/1ab81cdef9a214079e8a7fd0c4fb620c68004775) <code>google-modules: aoc: alsa_path: merge DAI call back functions into ops</code>
183. [5e571e70](https://github.com/sidharthify/android_kernel_google_gs201/commit/5e571e7027ed6c1d022b4299466aecf7ac1e98ac) <code>google-modules: aoc: Port the pantah additions to Linux 6.12</code>
184. [7e7a22f9](https://github.com/sidharthify/android_kernel_google_gs201/commit/7e7a22f959751b4523764a8e24445a85592be12e) <code>google-modules: wlan: bcm4389: Update to the pantah version from seventeen</code>
185. [15621756](https://github.com/sidharthify/android_kernel_google_gs201/commit/156217569ed41171e39e0e7b61c33709068c25b5) <code>google-modules: wlan: bcm4389: bcmdhd: add missing linux/sched/clock.h include</code>
186. [2a5cef9a](https://github.com/sidharthify/android_kernel_google_gs201/commit/2a5cef9a0e0c1f602f71c5f4c040c141f6751344) <code>google-modules: wlan: bcm4389: treewide: class_create() has changed in 6.4</code>
187. [da952073](https://github.com/sidharthify/android_kernel_google_gs201/commit/da952073f246252b78ca7745598bd7a76a04f9dd) <code>google-modules: wlan: bcm4389: bcmdhd: replace 0-length arrays with flexible arrays</code>
188. [e69daebb](https://github.com/sidharthify/android_kernel_google_gs201/commit/e69daebbbdb84458f730bcac01258419f2982e1d) <code>google-modules: wlan: bcm4389: kbuild: disable -fstrict-flex-arrays=3</code>
189. [499fb3d4](https://github.com/sidharthify/android_kernel_google_gs201/commit/499fb3d47e82cb81c6f644cf38bbe84f2353967f) <code>google-modules: wlan: bcm4389: bcmdhd: comply with the tdls_mgmt() list of parameters for v6.4</code>
190. [dea8bac8](https://github.com/sidharthify/android_kernel_google_gs201/commit/dea8bac8a93c52065b14637783ba73e21293cd82) <code>google-modules: wlan: bcm4389: bcmdhd: Update references to miniq_ingress to tcx_ingress for v6.6</code>
191. [ec45bd80](https://github.com/sidharthify/android_kernel_google_gs201/commit/ec45bd80b2c62696794530cf14fa7225dc77983e) <code>google-modules: wlan: bcm4389: bcmdhd4389: cfg80211: fix v6.7 build err due to change_beacon() update</code>
192. [d59bc1b1](https://github.com/sidharthify/android_kernel_google_gs201/commit/d59bc1b174f924fe161607c0b79b1299ae119997) <code>google-modules: wlan: bcm4389: bcmdhd4389: fix v6.7 build err due to wdev mutex removal</code>
193. [3d8c0e7a](https://github.com/sidharthify/android_kernel_google_gs201/commit/3d8c0e7af31b88313c45960f2233578b5207b91a) <code>google-modules: wlan: bcm4389: treewide: add missing bcmstdlib_s.h include (v6.8 compatibility)</code>
194. [8cbbd9a8](https://github.com/sidharthify/android_kernel_google_gs201/commit/8cbbd9a8a08391d520c9fe7186aff73211b620ab) <code>google-modules: wlan: bcm4389: bcmdhd: struct pci_driver::node is gone (v6.8 compatibility)</code>
195. [fca0ae28](https://github.com/sidharthify/android_kernel_google_gs201/commit/fca0ae286651bd2eff2568446e09ce07965007f5) <code>google-modules: wlan: bcm4389: bcmdhd4389: update cfg80211_ch_switch_notify() arguments (v6.9 compatibility)</code>
196. [53999c16](https://github.com/sidharthify/android_kernel_google_gs201/commit/53999c1689fce6a29aa195066ebb74f5e02367ef) <code>google-modules: wlan: bcm4389: bcmdhd: kstat_irqs is a struct now (v6.10 compatibility)</code>
197. [5e8ee840](https://github.com/sidharthify/android_kernel_google_gs201/commit/5e8ee8404ad8924994c044618446aaa725bd44fd) <code>google-modules: wlan: bcm4389: bcmdhd: comply with platform_driver::remove() returning void (v6.11 compatibility)</code>
198. [bb5a844b](https://github.com/sidharthify/android_kernel_google_gs201/commit/bb5a844bca6daedb47ab4b4512353a53327446b7) <code>google-modules: wlan: bcm4389: treewide: asm/unaligned.h has moved to linux/unaligned.h (v6.12 prep)</code>
199. [d557c203](https://github.com/sidharthify/android_kernel_google_gs201/commit/d557c20318616d06ecce6a4cf3017937b6f9ee44) <code>google-modules: wlan: bcm4389: treewide: const&#x27;ify char * arguments to of_* APIs</code>
200. [e285c991](https://github.com/sidharthify/android_kernel_google_gs201/commit/e285c991379dce1ec9c8a0e2b903c937a75d9576) <code>google-modules: wlan: bcm4389: Port the pantah driver to Linux 6.12</code>
201. [af63b16d](https://github.com/sidharthify/android_kernel_google_gs201/commit/af63b16da73bb7af6fa6a61dd499a957167e48eb) <code>google-modules: lwis: Update to the pantah version from seventeen</code>
202. [209dac58](https://github.com/sidharthify/android_kernel_google_gs201/commit/209dac58d6e4068f112e5dfbcc26f188d15b1eee) <code>google-modules: lwis: treewide: class_create() has changed in 6.4</code>
203. [349d6072](https://github.com/sidharthify/android_kernel_google_gs201/commit/349d607262903f51179617d026a730ee07677df4) <code>google-modules: lwis: GKI: Adapt to upstream dma-buf locking changes</code>
204. [12e78e21](https://github.com/sidharthify/android_kernel_google_gs201/commit/12e78e216ff7d53357d5ce114fdae0f9490d2747) <code>google-modules: lwis: use iommu_set_fault_handler for logging purposes (v6.9 preparation)</code>
205. [a505982e](https://github.com/sidharthify/android_kernel_google_gs201/commit/a505982e6316dee96ad7722bed3e610e4c922034) <code>google-modules: lwis: treewide: remove second parameter of __assign_str() (v6.10 compatibility)</code>
206. [734055a2](https://github.com/sidharthify/android_kernel_google_gs201/commit/734055a2a0e625dde9a9e5a4c27cb68d6853f1e7) <code>google-modules: lwis: treewide: const&#x27;ify &#x27;name&#x27; in lwis_xxx_get()</code>
207. [a73cf6e1](https://github.com/sidharthify/android_kernel_google_gs201/commit/a73cf6e1c0b9e7842ddec03a9cf7bb516ff7f916) <code>google-modules: bluetooth: broadcom: Update to the pantah version from seventeen</code>
208. [f879bf9f](https://github.com/sidharthify/android_kernel_google_gs201/commit/f879bf9f7b4454e12ecf987d3c97e9d0f001802f) <code>google-modules: bluetooth: broadcom: nitrous: comply with platform_driver::remove() returning void (v6.11 compatibility)</code>
209. [aefb90f8](https://github.com/sidharthify/android_kernel_google_gs201/commit/aefb90f883bbb766030230a672cbd300facbc579) <code>google-modules: nfc: Update to the pantah version from seventeen</code>
210. [31c890a8](https://github.com/sidharthify/android_kernel_google_gs201/commit/31c890a80e392a904e231913d3353ec269ab233d) <code>google-modules: nfc: i2c: convert to struct i2c_driver::probe_new() (prepare for v6.3 kernel)</code>
211. [52a7515a](https://github.com/sidharthify/android_kernel_google_gs201/commit/52a7515a6e02c9163b476e31d5127075b919c827) <code>google-modules: nfc: treewide: class_create() has changed in 6.4</code>
212. [463bdb1d](https://github.com/sidharthify/android_kernel_google_gs201/commit/463bdb1dd89571236bbe29fd6ece4805269ab528) <code>google-modules: nfc: i2c: switch back to use struct i2c_driver&#x27;s .probe() (prepare for v6.6 kernel)</code>
213. [b832e36b](https://github.com/sidharthify/android_kernel_google_gs201/commit/b832e36b672c372c7ad7273ea364dc5faaabb141) <code>google-modules: nfc: st33spi: switch to using spi_get_csgpiod() (v6.8 preparation)</code>
214. [30b56570](https://github.com/sidharthify/android_kernel_google_gs201/commit/30b565703e6a6e048f56608c29c4fb1feee8a2e1) <code>google-modules: nfc: treewide: no_llseek() is about to go away (v6.12 prep)</code>
215. [0f442248](https://github.com/sidharthify/android_kernel_google_gs201/commit/0f4422488b8a2fbfa3fa02d11798151ce12562f5) <code>google-modules: nfc: st54spi: Include linux/pinctrl/consumer.h</code>
216. [c3d0b10a](https://github.com/sidharthify/android_kernel_google_gs201/commit/c3d0b10ab8a10ff16a6d78fd4db02c5ff476ac50) <code>google-modules: power: mitigation: Update to the pantah version from seventeen</code>
217. [e943d8ba](https://github.com/sidharthify/android_kernel_google_gs201/commit/e943d8ba27b9cd253cbdc3ef5e35bd1c21ad9856) <code>google-modules: power: mitigation: bcl: use the thermal zone &#x27;devdata&#x27; accessor (v6.10 preparation)</code>
218. [2fcd8d62](https://github.com/sidharthify/android_kernel_google_gs201/commit/2fcd8d6261e856db5779b77a25debbcd4724ade4) <code>google-modules: power: mitigation: bcl: struct thermal_zone_device::trips changed type (v6.10 compatibility)</code>
219. [e7a03309](https://github.com/sidharthify/android_kernel_google_gs201/commit/e7a0330921e3e72087e91d31953f98e5e7fa3b85) <code>google-modules: power: mitigation: bcl: comply with platform_driver::remove() returning void (v6.11 compatibility)</code>
220. [6ba60304](https://github.com/sidharthify/android_kernel_google_gs201/commit/6ba6030492123c9eed29c95bc6e9dfdbbdea4b0b) <code>google-modules: power: mitigation: Fix odpm includes</code>
221. [81241d6b](https://github.com/sidharthify/android_kernel_google_gs201/commit/81241d6b22d6558dc450a5476ea33928d706dc2d) <code>google-modules: soc/gs: Add the BCL binding constants pantah uses</code>
222. [bc4f238f](https://github.com/sidharthify/android_kernel_google_gs201/commit/bc4f238fa84731a68695fd0feb5f6f98135c7a07) <code>google-modules: power: mitigation: Port the pantah BCL to Linux 6.12</code>
223. [a8e6f26c](https://github.com/sidharthify/android_kernel_google_gs201/commit/a8e6f26ca1c65e9b541eba65847f2910bb0e5d50) <code>google-modules: power: Optimize parsing reboot commands</code>
224. [34318494](https://github.com/sidharthify/android_kernel_google_gs201/commit/34318494ce88a3bbfd9542abbb148fc415a31504) <code>google-modules: amplifiers: Update to the pantah version from seventeen</code>
225. [3fe69a16](https://github.com/sidharthify/android_kernel_google_gs201/commit/3fe69a16ea98462f2fa35be3bbbf8d74ecbfae7b) <code>google-modules: amplifiers: amcs: struct class.devnode() takes a const * (compile against v6.2 kernel)</code>
226. [b0dc215d](https://github.com/sidharthify/android_kernel_google_gs201/commit/b0dc215d48e8fe824fa7d6270ca27ffca5304228) <code>google-modules: amplifiers: i2c: convert to struct i2c_driver::probe_new() (prepare for v6.3 kernel)</code>
227. [c62d82d2](https://github.com/sidharthify/android_kernel_google_gs201/commit/c62d82d298a6c6d3705eb37adc1cf0b5878c89a3) <code>google-modules: amplifiers: amcs: class_create() has changed in 6.4</code>
228. [26082086](https://github.com/sidharthify/android_kernel_google_gs201/commit/26082086ee479fb1c403f8f128a1b4941d9dd0b7) <code>google-modules: amplifiers: i2c: switch back to use struct i2c_driver&#x27;s .probe() (prepare for v6.6 kernel)</code>
229. [854b3d3b](https://github.com/sidharthify/android_kernel_google_gs201/commit/854b3d3b2586f4d598622fabd6ffe37f8bb577c4) <code>google-modules: amplifiers: treewide: convert asoc_xxx() to snd_soc_xxx() (v6.7 compatibility)</code>
230. [94434220](https://github.com/sidharthify/android_kernel_google_gs201/commit/94434220a26f4547954601dc1d1efc9584d2cbcf) <code>google-modules: amplifiers: treewide: replace strlcpy() with strscpy() (v6.8 compatibility)</code>
231. [ccf6832a](https://github.com/sidharthify/android_kernel_google_gs201/commit/ccf6832af6523e46e582038c2178b2a1d3d426c8) <code>google-modules: amplifiers: misc: cs40l25: don&#x27;t reimplement strscpy_pad() (v6.9 compatibility)</code>
232. [1442f5d5](https://github.com/sidharthify/android_kernel_google_gs201/commit/1442f5d52bc9f8d69c05501ac4022774b941c7fb) <code>google-modules: amplifiers: treewide: class_create() has changed in 6.4</code>
233. [1211e3a7](https://github.com/sidharthify/android_kernel_google_gs201/commit/1211e3a7fa3b1c854c5b240f810012a762b70467) <code>google-modules: amplifiers: i2c: convert to struct i2c_driver::probe_new() (v6.3 compatibility)</code>
234. [f36d1e49](https://github.com/sidharthify/android_kernel_google_gs201/commit/f36d1e49b3063d9c4bf1d86491d204c63d7ef513) <code>google-modules: amplifiers: treewide: fix $(srctree)/$(src)/ becomes $(src) (v6.10 compatibility)</code>
235. [5a99965e](https://github.com/sidharthify/android_kernel_google_gs201/commit/5a99965e398287cd37ed73ed820017fae5d09045) <code>google-modules: amplifiers: treewide: comply with platform_driver::remove() returning void (v6.11 compatibility)</code>
236. [605696cd](https://github.com/sidharthify/android_kernel_google_gs201/commit/605696cd0cb01926b4aa5fb5a7fb3b66b276860c) <code>google-modules: amplifiers: Use $(src) as is for the cs35l4x includes</code>
237. [5e4767ea](https://github.com/sidharthify/android_kernel_google_gs201/commit/5e4767ea72ba2d07cac094dbd258dff2a59739a0) <code>google-modules: uwb: Update to the pantah version from seventeen</code>
238. [082b37a9](https://github.com/sidharthify/android_kernel_google_gs201/commit/082b37a92b10a15f07acaf4343c7aac5ced58147) <code>google-modules: Build uwb from the pantah layout</code>
239. [f38c199e](https://github.com/sidharthify/android_kernel_google_gs201/commit/f38c199e204539021ec55856204ec39069ef124a) <code>google-modules: uwb: mac: fix compilation against v6.2 kernel (ieee802154_xmit_hw_error())</code>
240. [226d2411](https://github.com/sidharthify/android_kernel_google_gs201/commit/226d2411b0d7e3949acd6a07e3e94cdedbad18f9) <code>google-modules: uwb: mcps802154: fix compilation against v6.2 kernel (genl_family::pre_doit() ::post_doit())</code>
241. [902881bc](https://github.com/sidharthify/android_kernel_google_gs201/commit/902881bc6af24028ede7d1e8ced63d896fe2045b) <code>google-modules: uwb: treewide: replace strlcpy() with strscpy() (v6.8 compatibility)</code>
242. [12dab12f](https://github.com/sidharthify/android_kernel_google_gs201/commit/12dab12ff59a7fa41cfcf48594eb00f2e9bf5842) <code>google-modules: uwb: dw3000: follow renaming of SPI &#x27;master&#x27; to &#x27;controller&#x27; (v6.9 preparation)</code>
243. [7d78378b](https://github.com/sidharthify/android_kernel_google_gs201/commit/7d78378b694eb5d8e72f4db02e5385b9ab5ad434) <code>google-modules: uwb: treewide: remove second parameter of __assign_str() (v6.10 compatibility)</code>
244. [cdbf2881](https://github.com/sidharthify/android_kernel_google_gs201/commit/cdbf288133eb08a2b612dc1c62adf5a376208ae8) <code>google-modules: uwb: treewide: fix $(srctree)/$(src)/ becomes $(src) (v6.10 compatibility)</code>
245. [28240a9b](https://github.com/sidharthify/android_kernel_google_gs201/commit/28240a9b380d646f2319a9f9b666616005fb707d) <code>google-modules: uwb: treewide: asm/unaligned.h has moved to linux/unaligned.h (v6.12 compat)</code>
246. [b215a8b9](https://github.com/sidharthify/android_kernel_google_gs201/commit/b215a8b944a0d3c970f9de2d3d527f261c58dbeb) <code>google-modules: aoc: Only build DP audio with the display DP audio</code>
247. [ba59ade3](https://github.com/sidharthify/android_kernel_google_gs201/commit/ba59ade3d24781fa5f8b4d4dcdb511df4c1e1e9b) <code>gs201_defconfig: Enable Rust like GKI</code>
248. [e9b9acd3](https://github.com/sidharthify/android_kernel_google_gs201/commit/e9b9acd3a26df3ee9f1bb03a34317569eaa2e9a3) <code>build_config: Add deferred-free-helper, page_pool, and boot_device_spi to vendor_kernel_boot</code>
249. [c1b092a9](https://github.com/sidharthify/android_kernel_google_gs201/commit/c1b092a9be60cb1fd3b5b26feff5ce805296936e) <code>google-modules: touch: common: Don&#x27;t free devm GPIOs and IRQ in tbn_remove</code>
250. [cd53dd63](https://github.com/sidharthify/android_kernel_google_gs201/commit/cd53dd63a57930b5c81e326cf9c2ebe6e44f508a) <code>google-modules: soc/gs: pl330: Read the wrapper addresses as single cells</code>
251. [00729449](https://github.com/sidharthify/android_kernel_google_gs201/commit/007294495d62eb02cd68a2917460b6b559fbc20e) <code>google-modules: soc/gs: pl330: Reset req_running when a request completes</code>
252. [dd8a9fbd](https://github.com/sidharthify/android_kernel_google_gs201/commit/dd8a9fbd92a48302d06bb44fb86555171fab0cb6) <code>google-modules: soc/gs: gsa: Open the GSA S2MPU for data transfers without pKVM</code>
253. [0b9bc7fd](https://github.com/sidharthify/android_kernel_google_gs201/commit/0b9bc7fd7b28d9c32d892843ab086879182b087d) <code>google-modules: soc/gs: dts: Use the gpio suffix for the gs201 TCPC interrupt</code>
254. [61f453c8](https://github.com/sidharthify/android_kernel_google_gs201/commit/61f453c8a884e978267c1dce5dab7b50587f1dd8) <code>google-modules: soc/gs: phy: usbdrd: Open the HSI0 S2MPU without pKVM</code>
255. [872d23fc](https://github.com/sidharthify/android_kernel_google_gs201/commit/872d23fc39a39589de55b8cc77729ffd445c846a) <code>google-modules: soc/gs: dts: Set pasid-num-bits for the gs201 TPU and Aurora</code>
256. [2864de0a](https://github.com/sidharthify/android_kernel_google_gs201/commit/2864de0a37179c25d62cfae31c0577c7c98eb083) <code>google-modules: soc/gs: dts: Hand the gs201 TPU S2MPU to janeiro</code>
257. [78dd9737](https://github.com/sidharthify/android_kernel_google_gs201/commit/78dd9737d6fd982e49c3c3ce5173c4b2f9930a98) <code>google-modules: edgetpu: janeiro: Treat IOMMU faults as handled again</code>
258. [0436ae53](https://github.com/sidharthify/android_kernel_google_gs201/commit/0436ae5366f036273d833ea340117a7be660f9ac) <code>google-modules: edgetpu: janeiro: Restore TPU shareability on every power-up</code>
259. [3cb09463](https://github.com/sidharthify/android_kernel_google_gs201/commit/3cb09463c661d4d3bb2960cb8f0b9f5a74bfb234) <code>google-modules: edgetpu: janeiro: Open the TPU S2MPU without pKVM</code>
260. [c9aefb26](https://github.com/sidharthify/android_kernel_google_gs201/commit/c9aefb26e5e148644bd71eee4337664450b02f71) <code>google-modules: gxp: gs201: Treat IOMMU faults as handled again</code>
261. [5f1d49ca](https://github.com/sidharthify/android_kernel_google_gs201/commit/5f1d49ca4377a2ac01731187de0537b2aff51c58) <code>google-modules: soc/gs: Import modemctl from seventeen</code>
262. [39cad1e0](https://github.com/sidharthify/android_kernel_google_gs201/commit/39cad1e0e7211d221e6f9f330411d96cce6b82c9) <code>google-modules: soc/gs: cpif: Replace with radio/samsung/s5300 from seventeen</code>
263. [a4c763b4](https://github.com/sidharthify/android_kernel_google_gs201/commit/a4c763b42f84ff3df9bdfc18b5b289a17f5322d2) <code>google-modules: Use soc/google/modem_notifier.h again</code>
264. [796063ad](https://github.com/sidharthify/android_kernel_google_gs201/commit/796063ad1a21f034caefd87444d3bfc53fa9eeeb) <code>gs201_defconfig: Build the modem like pantah</code>
265. [5d300972](https://github.com/sidharthify/android_kernel_google_gs201/commit/5d3009725993453ffc73ec6f0c974565b75c9c70) <code>google-modules: soc/gs: Use seventeen&#x27;s modem headers</code>
266. [7b104566](https://github.com/sidharthify/android_kernel_google_gs201/commit/7b104566a77a8e2eac2a9db9791d3e5cf940455d) <code>google-modules: soc/gs: cpif: Port to Linux 6.12</code>
267. [0fd9bd3c](https://github.com/sidharthify/android_kernel_google_gs201/commit/0fd9bd3cf9ce71396f7b14f5f9f6a5839309bc23) <code>google-modules: soc/gs: pcie: Add exynos_pcie_set_msi_ctrl_addr()</code>
268. [c9a0d044](https://github.com/sidharthify/android_kernel_google_gs201/commit/c9a0d044f6dfbec43fb58959638151853665902e) <code>google-modules: soc/gs: Add an S2MPU pass-through driver for kernels without pKVM</code>
269. [b9531156](https://github.com/sidharthify/android_kernel_google_gs201/commit/b953115616c277f9d43c61f8c215dc403df5a509) <code>build_config: Add s2mpu-passthrough to vendor_kernel_boot</code>
270. [445b2a2f](https://github.com/sidharthify/android_kernel_google_gs201/commit/445b2a2f0e0c9d0c4be284c7164b7ed2f25466ce) <code>gs201_defconfig: Enable S2MPU_PASSTHROUGH</code>
271. [20347782](https://github.com/sidharthify/android_kernel_google_gs201/commit/203477826c09011c43c54b018de73d90b7b67417) <code>google-modules: soc/gs: dts: Use pantah&#x27;s S5300 modem values</code>
272. [106e76f0](https://github.com/sidharthify/android_kernel_google_gs201/commit/106e76f0cd38364547d132e7061ace18668303bb) <code>google-modules: display: Keep the dqe class name alive</code>
273. [d8f419c4](https://github.com/sidharthify/android_kernel_google_gs201/commit/d8f419c4a79e73d2df590835a3a74e852b1a57c8) <code>build_config: Load the debug and test modules last in vendor_kernel_boot</code>
274. [c1a165d9](https://github.com/sidharthify/android_kernel_google_gs201/commit/c1a165d9a149d332f9478d7d170c3221f3643a1d) <code>google-modules: bms: google_battery: Answer the charge limits in the gbms getter</code>
275. [b6e77c66](https://github.com/sidharthify/android_kernel_google_gs201/commit/b6e77c666f24cb4ce0ab8bc9cb6b2317ca95f140) <code>google-modules: soc/gs: pcie: Save the root port after the first link-up</code>
276. [fa14c1f2](https://github.com/sidharthify/android_kernel_google_gs201/commit/fa14c1f289a065dfbe1c80208fbfed04900bcf61) <code>acpm_ipc: Disable logging bloat</code>
277. [02fb7537](https://github.com/sidharthify/android_kernel_google_gs201/commit/02fb75377bdc365fb8db56bf0361f8a3cf874440) <code>exynos-dm: Fix memory leaks in exynos_dm_topological_sort()</code>
278. [1d55989d](https://github.com/sidharthify/android_kernel_google_gs201/commit/1d55989dbda8ef9f93625a42ce0686b410d68307) <code>exynos-pd: Fix memory leak in exynos_pd_genpd_init()</code>
279. [811ec9b7](https://github.com/sidharthify/android_kernel_google_gs201/commit/811ec9b781c9a01ad540c928d9b1e7cc6c11a644) <code>google-modules: metrics: Don&#x27;t hook irqs and context switches by default</code>
280. [d4113b08](https://github.com/sidharthify/android_kernel_google_gs201/commit/d4113b0823499b5692d50dde5f807db8c49480d6) <code>gs201_defconfig: Enable power efficient workqueues by default</code>
281. [d32c10ad](https://github.com/sidharthify/android_kernel_google_gs201/commit/d32c10ad2fef4fe598903a4722df345673e4c861) <code>cal-if: Read from MMIO memory with the correct accessor</code>
282. [1195276c](https://github.com/sidharthify/android_kernel_google_gs201/commit/1195276c758ae5e65b7891fbda065f10c8847ccb) <code>google_battery: Fix strncmp() OOB read in batt_check_pairing_state()</code>
283. [063e6b7e](https://github.com/sidharthify/android_kernel_google_gs201/commit/063e6b7ebe68ce1d2b341975ec1e01af831681b8) <code>max77759_charger: Fix out-of-bounds write in max77759_external_reg_read()</code>
284. [f2a440b5](https://github.com/sidharthify/android_kernel_google_gs201/commit/f2a440b5f062eea3e64acbff9645081a0935b502) <code>bcl: Make trigger_br_stats write-only</code>
285. [8370e4e2](https://github.com/sidharthify/android_kernel_google_gs201/commit/8370e4e2f50ba2715b83d6f629be2c3e8ca4fa8b) <code>gs_panel: Remove drm clock static assert since it&#x27;s invalid C code</code>
286. [5c3b0761](https://github.com/sidharthify/android_kernel_google_gs201/commit/5c3b0761a076c73886a80deaf0ac153fa6361b21) <code>aoc: Fix probe error handling</code>
287. [e178f2e4](https://github.com/sidharthify/android_kernel_google_gs201/commit/e178f2e4e1dc59188f1310245a9ed45068a69235) <code>uwb: Don&#x27;t bail out when there&#x27;s no module owner</code>
288. [6b5054c7](https://github.com/sidharthify/android_kernel_google_gs201/commit/6b5054c75c9e3a01509dd5d59a85c67401c60b1a) <code>exynos-bts: Don&#x27;t bail out when debugfs creation fails</code>
289. [d15fc767](https://github.com/sidharthify/android_kernel_google_gs201/commit/d15fc7676b332b0066289fbbb6ac161873267b70) <code>dw3000: Don&#x27;t bail out when debugfs creation fails</code>
290. [ca1fa1a7](https://github.com/sidharthify/android_kernel_google_gs201/commit/ca1fa1a7b885fb1f49104adaa08334ee92760df1) <code>gcip: Don&#x27;t bail out when debugfs creation fails</code>
291. [4259e7cd](https://github.com/sidharthify/android_kernel_google_gs201/commit/4259e7cdb22399270df8c5e7a84547596aca2fa2) <code>max77729_charger: Don&#x27;t return error from probe when debugfs creation fails</code>
292. [aeaa4c6f](https://github.com/sidharthify/android_kernel_google_gs201/commit/aeaa4c6fe6db32836cceee945bc45dce8528e8e3) <code>max77729_pmic: Don&#x27;t return error from probe when debugfs creation fails</code>
293. [5637ca8a](https://github.com/sidharthify/android_kernel_google_gs201/commit/5637ca8ab3349ea27d3322a0ca0961047424eddc) <code>aoc: Remove USB vendor hook unregister</code>
294. [24edde30](https://github.com/sidharthify/android_kernel_google_gs201/commit/24edde305d218be1d42dfed1f3a87d38da5ba710) <code>mm: Don&#x27;t warn on page allocation failures for OOM-killed processes</code>
295. [9fdb7d8a](https://github.com/sidharthify/android_kernel_google_gs201/commit/9fdb7d8af44c88265d0aaa8184714abeb636ccc2) <code>synaptics: Fix firmware reflash memory leak</code>
296. [8afa8b10](https://github.com/sidharthify/android_kernel_google_gs201/commit/8afa8b1003287829ff63a198698103fe74261d15) <code>bcmdhd: Fix memory leak in wl_cfgvendor_nan_stop_handler()</code>
297. [47175b8c](https://github.com/sidharthify/android_kernel_google_gs201/commit/47175b8c022cf0f7ee648200f4ba15e09bb2c0d5) <code>bcmdhd: Fix missing break in wl_cfgvendor_twt_setup() switch statement</code>
298. [5df6b68f](https://github.com/sidharthify/android_kernel_google_gs201/commit/5df6b68f157e617538bb046b2993138fb6d6a78d) <code>bcmdhd: Fix memory leak in wl_cellavoid_apply_txpwrcap()</code>
299. [0c8e8f5f](https://github.com/sidharthify/android_kernel_google_gs201/commit/0c8e8f5feedef05719878a701d317f7066764a33) <code>bcmdhd: Fix memory leak of entire sih structure</code>
300. [65d38d87](https://github.com/sidharthify/android_kernel_google_gs201/commit/65d38d8785d8733735ef30fe8610468821531b3a) <code>bcmdhd: Fix out-of-bounds read for empty neighbor report frames</code>
301. [7857d79f](https://github.com/sidharthify/android_kernel_google_gs201/commit/7857d79f2fa708c05070a232a68f3abf4cc16621) <code>gvotable: Fix missing result unlock in gvotable_set_default()</code>
302. [f0752f87](https://github.com/sidharthify/android_kernel_google_gs201/commit/f0752f87e5e91b8d470928ef06ce83f6c4485a36) <code>cs40l26: Fix request_firmware() error handling</code>
303. [01d7b4c0](https://github.com/sidharthify/android_kernel_google_gs201/commit/01d7b4c0d0c0b2a3c46bb8346165fd40cdfe1e92) <code>cs40l26: Fix coeff_files memory leaks</code>
304. [a4904532](https://github.com/sidharthify/android_kernel_google_gs201/commit/a4904532316c7d5f613c94e34f5aab6d4fad7a1d) <code>cpuidle: Reject idle entry if need_resched() is true</code>
305. [7bdf760e](https://github.com/sidharthify/android_kernel_google_gs201/commit/7bdf760e22bedca9da33cb1e5dbd6758c74f42f6) <code>slg51002-regulator: Fix incorrect loop bounds in slg51002_work_func()</code>
306. [f4428747](https://github.com/sidharthify/android_kernel_google_gs201/commit/f4428747ee525bfc30a8ef796f4789945b4442a7) <code>google_ttf: Fix cascading out-of-bounds reads in ttf_cstr()</code>
307. [2059d752](https://github.com/sidharthify/android_kernel_google_gs201/commit/2059d75232f07e61e45fb6cdf2a393a6d7798e48) <code>media: mfc: Fix HDR10+ decode memory leak</code>
308. [255c6557](https://github.com/sidharthify/android_kernel_google_gs201/commit/255c65577eb8395d96db8068db6224b850f6b554) <code>trusty: Don&#x27;t disable preemption in nop kthread</code>
309. [89d18c12](https://github.com/sidharthify/android_kernel_google_gs201/commit/89d18c12f6393f9867fa7a685bf90691107fa733) <code>exynos-bts: Fix races due to incorrect lock usage when updating bw votes</code>
310. [ead046e4](https://github.com/sidharthify/android_kernel_google_gs201/commit/ead046e446a8424105c862109ce1b776e1b55f48) <code>cs35l41: Fix out-of-bounds bit shift in cs35l41_otp_unpack()</code>
311. [faa0aca6](https://github.com/sidharthify/android_kernel_google_gs201/commit/faa0aca6f1184f724b5af474c2e7440c20e4f6c3) <code>bcl: Defer probe until battery power supply is ready</code>
312. [da636453](https://github.com/sidharthify/android_kernel_google_gs201/commit/da636453aaec283dde17612df0ad30bad6e37cab) <code>drm: samsung: Disable heavy DMA debug IRQs</code>
313. [2f82f1f7](https://github.com/sidharthify/android_kernel_google_gs201/commit/2f82f1f74eba3bc8fe68ee273084c72eab35b446) <code>drm: samsung: Don&#x27;t busy wait for CGC DMA completion</code>
314. [ab626e21](https://github.com/sidharthify/android_kernel_google_gs201/commit/ab626e218c46598026d4dbe3090d4bf9e11269bf) <code>drm: samsung: Don&#x27;t contribute to load avg when waiting for flip_done</code>
315. [55210113](https://github.com/sidharthify/android_kernel_google_gs201/commit/552101131170d105461f7aef736d25c9cac58caa) <code>drm: samsung: Use idle usleep in decon_wait_earliest_process_time()</code>
316. [03f0fb91](https://github.com/sidharthify/android_kernel_google_gs201/commit/03f0fb916077a5d395497087a2b20bfd259a8eee) <code>sched/completion: Expose wait_for_common*() to drivers</code>
317. [96541cb1](https://github.com/sidharthify/android_kernel_google_gs201/commit/96541cb10cd0201fd5aaba693621570f528801bb) <code>sched/completion: Export wait_for_common*() to modules</code>
318. [1709d3dc](https://github.com/sidharthify/android_kernel_google_gs201/commit/1709d3dc7e40459f872435b699dbf48cbf9c5775) <code>drm: Convert CPU-invariant uninterruptible waits to TASK_IDLE</code>
319. [250918a4](https://github.com/sidharthify/android_kernel_google_gs201/commit/250918a4270ae0d23e7d22436f66d1688697eb86) <code>goog_touch: Disable kfifo debug bloat</code>
320. [97186a64](https://github.com/sidharthify/android_kernel_google_gs201/commit/97186a64900d6ee5162d083877ff152d06b0343e) <code>arm64: lib: Remove fallback to generic crc32</code>
321. [fc873bef](https://github.com/sidharthify/android_kernel_google_gs201/commit/fc873befc246ca31ad2a7dc8f73a85f2cebadf72) <code>binder: Stub out debug prints by default</code>
322. [d0fc420b](https://github.com/sidharthify/android_kernel_google_gs201/commit/d0fc420b3e7ab4bb27e38ffb107c863ad997f104) <code>selinux: Avoid dynamic memory allocation for INITCONTEXTLEN buffers</code>
323. [d481b65d](https://github.com/sidharthify/android_kernel_google_gs201/commit/d481b65d1749afbe8fb94800a56c49e8cb1ed9e7) <code>selinux: Avoid dynamic memory allocation for temporary scontext buffers</code>
324. [596a8c95](https://github.com/sidharthify/android_kernel_google_gs201/commit/596a8c95d35b99cae09c3f885cf32250e205613c) <code>kernel: Eliminate dynamic memory allocation in prctl_set_vma()</code>
325. [ede9500d](https://github.com/sidharthify/android_kernel_google_gs201/commit/ede9500dfb0ba5ead81e976653dabd2f193f8bdd) <code>drm/bridge: Eliminate dynamic memory allocation for one out bus format</code>
326. [97737233](https://github.com/sidharthify/android_kernel_google_gs201/commit/97737233eef0cd30f83a24d4d30d4bb7e4be26e5) <code>clocksource: exynos_mct: Remove redundant tick stop from ISR</code>
327. [f07f995d](https://github.com/sidharthify/android_kernel_google_gs201/commit/f07f995de9701728bc5521b6a950f58975f1c20b) <code>tcpci_max77759: Remove useless hard IRQ handler</code>
328. [56190d11](https://github.com/sidharthify/android_kernel_google_gs201/commit/56190d114bf75d801e6cdb63a35c03dcdebe69fe) <code>exynos-pd: hsi0: Silence exynos_pd_hsi0_ldo_manual_control() log spam</code>
329. [375d9b3f](https://github.com/sidharthify/android_kernel_google_gs201/commit/375d9b3f7a992dcafe650703afa915b5328fbe7a) <code>acpm_dvfs: Remove sched_clock() calls</code>
330. [e382632f](https://github.com/sidharthify/android_kernel_google_gs201/commit/e382632fd17d9aab6547fd754d938eece2df4019) <code>goog_touch: Make debug scnprintfs in touch offload hot paths conditional</code>
331. [e3b1ccb3](https://github.com/sidharthify/android_kernel_google_gs201/commit/e3b1ccb3911b4bffa3f14ca1ac9ec05574efc109) <code>media: videobuf2: Perform a synchronized wake for waiting processes</code>
332. [c6b0d0bd](https://github.com/sidharthify/android_kernel_google_gs201/commit/c6b0d0bda9f6d3dfabf1d2461aad867d81b255c3) <code>exynos_pm_qos: Eliminate rwlock and associated debug code</code>
333. [8fc5e6c4](https://github.com/sidharthify/android_kernel_google_gs201/commit/8fc5e6c40b68e806d827b21487c5292ea3686d98) <code>exynos-cpupm: Use an atomic notifier for SICD notifications</code>
334. [4808939f](https://github.com/sidharthify/android_kernel_google_gs201/commit/4808939f84e22e3c395f49fa23b4e53c36f28131) <code>exynos-bts: Convert btsdev-&gt;mutex_lock into an rt_mutex lock</code>
335. [3e31e02b](https://github.com/sidharthify/android_kernel_google_gs201/commit/3e31e02b88271db9883f3909d7df217408b8bca0) <code>bcmdhd: Unconditionally enable BCM_USE_PLATFORM_STRLCPY</code>
336. [45ab0a0a](https://github.com/sidharthify/android_kernel_google_gs201/commit/45ab0a0a4b784447b7529176c871913c1f0b3777) <code>bcmdhd: Make Google SKU info variables static</code>
337. [69a7a691](https://github.com/sidharthify/android_kernel_google_gs201/commit/69a7a69101efe104c304986cb34dcf9d278c3d67) <code>bcmdhd: Don&#x27;t require the chipset to be enumerated on bus at driver init</code>
338. [c89fba00](https://github.com/sidharthify/android_kernel_google_gs201/commit/c89fba00befc0a60147c710d6e11b32af9b10ee8) <code>mali_pixel: Disable CONFIG_MALI_PIXEL_STATS</code>
339. [2c540a91](https://github.com/sidharthify/android_kernel_google_gs201/commit/2c540a9167e064418ccd85a784bd0b8a6e7a01dd) <code>acpm_ipc: Don&#x27;t busy wait when sending data from process context</code>
340. [5141d7bf](https://github.com/sidharthify/android_kernel_google_gs201/commit/5141d7bf6dc15fd2dd27c43fa7ff446304dbb51d) <code>bcmdhd: Fix waiting for DS-EXIT when using DPC thread</code>
341. [c59b1019](https://github.com/sidharthify/android_kernel_google_gs201/commit/c59b10196707dba64d042077e99e7149c4266523) <code>bcmdhd: Use real-time kthread instead of tasklet for packet processing</code>
342. [87651c35](https://github.com/sidharthify/android_kernel_google_gs201/commit/87651c35a5b8a319cfe0724ccf41367e0bb440cc) <code>bcmdhd: Optimize DPC thread wake-up</code>
343. [5d8aaa5e](https://github.com/sidharthify/android_kernel_google_gs201/commit/5d8aaa5eb3ac8b31af2748ec5e7ac3caf3d0eda0) <code>bcmdhd: Make DPC thread RT friendly</code>
344. [212e854a](https://github.com/sidharthify/android_kernel_google_gs201/commit/212e854ab5eea1c95ef6216a1fd4da816ab09b4d) <code>bcmdhd: Remove errant preempt disables from wl_cfgscan callbacks</code>
345. [3d457f3a](https://github.com/sidharthify/android_kernel_google_gs201/commit/3d457f3a8e33336ed0acef04cadc5f1f65428851) <code>bcmdhd: Don&#x27;t pin the DPC thread to CPU0</code>
346. [d6054859](https://github.com/sidharthify/android_kernel_google_gs201/commit/d6054859c9e6bfe5cbf4748e1607039a9ee02340) <code>bcmdhd: Disable parallel TX packet processing</code>
347. [98269087](https://github.com/sidharthify/android_kernel_google_gs201/commit/98269087c7a3467d7f2d8ca8e3ec4c22d6e4825f) <code>bcmdhd: Remove wake_lock_timeout() from wake_unlock() path</code>
348. [f4cb352c](https://github.com/sidharthify/android_kernel_google_gs201/commit/f4cb352c3f6c52f318527a50b9b3abf39107ce3a) <code>bcmdhd: Reduce OOB wake lock timeout from 500 ms to 100 ms</code>
349. [a34bc935](https://github.com/sidharthify/android_kernel_google_gs201/commit/a34bc935d51fd97290853a2bf24dec3b6b175e0c) <code>bcmdhd: Disable all logging due to intolerable log spam</code>
350. [671263ac](https://github.com/sidharthify/android_kernel_google_gs201/commit/671263acd29418d316f4a2fa6b0368b2cb3082a0) <code>mali_kbase: Improve DVFS utilization accuracy</code>
351. [d4aae019](https://github.com/sidharthify/android_kernel_google_gs201/commit/d4aae019b9f4bbfb4840a1b831a97cef6fce9045) <code>eh: Reduce unnecessary wake ups for the compression thread</code>
352. [f2c1382f](https://github.com/sidharthify/android_kernel_google_gs201/commit/f2c1382f4402732b33bb61e6c266b534f32189b4) <code>eh: Use real-time priority for the compression thread</code>
353. [22580c05](https://github.com/sidharthify/android_kernel_google_gs201/commit/22580c057ca84f049384f78dc7c6b22e522e0ff1) <code>PM / freezer: Reduce freeze timeout to 1 second for Android</code>
354. [6196887a](https://github.com/sidharthify/android_kernel_google_gs201/commit/6196887a0d7d4d7b814c32f512deb221adce5441) <code>bcmdhd: Downgrade the DPC thread from SCHED_FIFO to SCHED_NORMAL</code>
355. [765e28b7](https://github.com/sidharthify/android_kernel_google_gs201/commit/765e28b7b0df21815dabfa7c38487db625ecfd0d) <code>bcmdhd: Disable as much debug bloat as possible</code>
356. [fdc7e124](https://github.com/sidharthify/android_kernel_google_gs201/commit/fdc7e1241874a9c9286be007ed3623aa89fe0b8e) <code>watchdog: Align softlockup timers across CPUs</code>
357. [8649e781](https://github.com/sidharthify/android_kernel_google_gs201/commit/8649e781fba8736a1c2f669b5c3b287b36fb5e3d) <code>google-modules: hardlockup-watchdog: Align timers with the softlockup detector</code>
358. [cbcbfa00](https://github.com/sidharthify/android_kernel_google_gs201/commit/cbcbfa00eb0cae6bbd669fe663404a1bc9db14d2) <code>can: Disable the statistics timer by default</code>
359. [27ef224a](https://github.com/sidharthify/android_kernel_google_gs201/commit/27ef224ad441696fc0a4208aa91404143bc71b17) <code>watchdog: Drop the slack from softlockup timers</code>
360. [80b03e8f](https://github.com/sidharthify/android_kernel_google_gs201/commit/80b03e8ffbdb07c84a3f7940f631c8894e7711db) <code>google-modules: hardlockup-watchdog: Drop the slack from the timers</code>
361. [4b39196f](https://github.com/sidharthify/android_kernel_google_gs201/commit/4b39196f0b51e83d72fa26213ea3b92de97643d8) <code>Revert &quot;bcmdhd: Unconditionally enable BCM_USE_PLATFORM_STRLCPY&quot;</code>
362. [c278f0e1](https://github.com/sidharthify/android_kernel_google_gs201/commit/c278f0e1b1e1f39b2110c459e4cc6c0c0900bb1b) <code>google-modules: bcm4389: Disable Werror to avoid build failures</code>
363. [e87712c7](https://github.com/sidharthify/android_kernel_google_gs201/commit/e87712c7002a399ccfe67c06f23979299421dcdb) <code>gs201_defconfig: Enable lazy RCU by default</code>
364. [60fe9de6](https://github.com/sidharthify/android_kernel_google_gs201/commit/60fe9de675110f8293fec223c91ea8787974315d) <code>gs201_defconfig: Use BBR for TCP congestion control</code>
365. [e7f1527c](https://github.com/sidharthify/android_kernel_google_gs201/commit/e7f1527cb3f82fd2f70cbdfd79b69ed3ec30ece2) <code>gs201_defconfig: Enable deferrable KFENCE timer</code>
366. [830f6024](https://github.com/sidharthify/android_kernel_google_gs201/commit/830f60247f6138188ac3e97d1ecae9581dcc40f3) <code>soc/google/cpif: Block tpmon CPU/INT/MIF frequency boosts</code>
367. [29672c19](https://github.com/sidharthify/android_kernel_google_gs201/commit/29672c19186257be22458936345e7c16a7d776a1) <code>soc/google/cpif: Block tpmon CPU affinity hints</code>
368. [e1b0f25f](https://github.com/sidharthify/android_kernel_google_gs201/commit/e1b0f25f07b69622d41c727d1c20235987a312f5) <code>mm: Disable proactive compaction by default</code>
369. [7dc5664c](https://github.com/sidharthify/android_kernel_google_gs201/commit/7dc5664c93fed5ec0f3805a96c4a1c3e45d835b8) <code>mm: Disable watermark boosting by default</code>
370. [62176312](https://github.com/sidharthify/android_kernel_google_gs201/commit/621763129ee62c33f695cbd1bf4ce1b644469131) <code>gs201_defconfig: Stop building test modules</code>
371. [3f621976](https://github.com/sidharthify/android_kernel_google_gs201/commit/3f621976f1a9153dbcb74152f6870f99015d38eb) <code>pcie: exynos: Memoize ep_l1ss_cap_off as an optimization</code>
372. [3eb36675](https://github.com/sidharthify/android_kernel_google_gs201/commit/3eb366753fac2ef54af0ceb5383c6979edcc465a) <code>watchdog: s3c2410_wdt: Remove vendor hook unregister</code>
373. [4ab6f96c](https://github.com/sidharthify/android_kernel_google_gs201/commit/4ab6f96c2a785d4951a7957f0e1171fc6a5540b0) <code>aoc: alsa: Fix compilation when audiometrics is disabled</code>
374. [d2afc8f4](https://github.com/sidharthify/android_kernel_google_gs201/commit/d2afc8f43d2c479561c8702edbaf3c1a58df1cc4) <code>eh: Increase hardware fifo size to 4096 pages</code>
375. [4d850589](https://github.com/sidharthify/android_kernel_google_gs201/commit/4d8505894967bed4ed1760a2be89d18c3e897f2d) <code>cpufreq: exynos-acme: Register energy model after registering CPUFreq</code>
376. [c63ff682](https://github.com/sidharthify/android_kernel_google_gs201/commit/c63ff682d568a564704f3902bbf0313022e267ed) <code>pcie: exynos: Use the internal irq_set_wake() helper to set IRQ wake</code>
377. [ca16c9b2](https://github.com/sidharthify/android_kernel_google_gs201/commit/ca16c9b272bf85ef1cb4db57e383c4c48c906664) <code>i2c: exynos5: Silence noisy error and info logs</code>
378. [02a245aa](https://github.com/sidharthify/android_kernel_google_gs201/commit/02a245aaa519c5fc2b12ea8a734420788ae92b76) <code>gvotable: Fix unbalanced mutex unlock by non-owner</code>
379. [431c48e3](https://github.com/sidharthify/android_kernel_google_gs201/commit/431c48e3596271fbf75e209d2103b508b42774d0) <code>hardlockup_watchdog: Don&#x27;t cancel dying CPUs&#x27; hrtimers locally</code>
380. [40694ec5](https://github.com/sidharthify/android_kernel_google_gs201/commit/40694ec591c9c1fe4c1bd5bd07336bc59e956518) <code>scsi: ufs: pixel: Disable all command logging and stats collection</code>
381. [e7655cf6](https://github.com/sidharthify/android_kernel_google_gs201/commit/e7655cf654c60a644a3d4ad5c516f48575262029) <code>eh: Overhaul software fifo queue to take unlimited requests</code>
382. [83385da9](https://github.com/sidharthify/android_kernel_google_gs201/commit/83385da9397522a7e7e22030c63522bbff6084bf) <code>eh: Make the compression thread more efficient</code>
383. [22085312](https://github.com/sidharthify/android_kernel_google_gs201/commit/22085312c77c72c523dd35972cdfc6c6d13e40dd) <code>eh: Use interrupts to wait for compression completion</code>
384. [3923b6cb](https://github.com/sidharthify/android_kernel_google_gs201/commit/3923b6cbab5643efd19cb5c73576e2ab1b1a3693) <code>eh: Make the sw_fifo emptiness check lockless</code>
385. [e44a67cc](https://github.com/sidharthify/android_kernel_google_gs201/commit/e44a67cc3b4b3534b90d5c049e091de0d72868a7) <code>Revert &quot;aoc: alsa: Fix compilation when audiometrics is disabled&quot;</code>
386. [f7eb2396](https://github.com/sidharthify/android_kernel_google_gs201/commit/f7eb2396a3da5aa0c8f7406dfe06e08b91bf4672) <code>google-modules: soc/gs: s2mpu-passthrough: Leave S2MPUs alone during system sleep</code>
387. [e90df556](https://github.com/sidharthify/android_kernel_google_gs201/commit/e90df556e7d3a4175f029b99f063e2132a84a782) <code>google-modules: video/gchips: Add the soc/gs include path</code>
388. [3b27d1bd](https://github.com/sidharthify/android_kernel_google_gs201/commit/3b27d1bdee69896940fc42403c6a2a57f56f79df) <code>google-modules: soc/gs: dts: Use the 6.12 bigocean property names</code>
389. [a0fe563a](https://github.com/sidharthify/android_kernel_google_gs201/commit/a0fe563a07454daee63c4b62adba6c6e8f791373) <code>gs201_defconfig: Enable the BigOcean video codec</code>
390. [d2238890](https://github.com/sidharthify/android_kernel_google_gs201/commit/d2238890a7ea78417955cce5124dd3b512c10092) <code>google-modules: soc/gs: s2mpu-passthrough: Restore the always-on S2MPUs</code>
391. [5d0ccfe1](https://github.com/sidharthify/android_kernel_google_gs201/commit/5d0ccfe1a91d4d79194b6df6f736cbe9d1a05d5a) <code>sched: Restore the 6.1 vendor data sizes in task_struct and rq</code>
392. [f9836ac6](https://github.com/sidharthify/android_kernel_google_gs201/commit/f9836ac6873ffcc2b2c4b63db7d242a453f0e15c) <code>sched/fair: Export cpu_util_cfs()</code>
393. [78061b7f](https://github.com/sidharthify/android_kernel_google_gs201/commit/78061b7fe527607cbe954a2cd9afcd283bd7deeb) <code>google-modules: soc/gs: cal-if: Add a cluster enable callback</code>
394. [e24869d7](https://github.com/sidharthify/android_kernel_google_gs201/commit/e24869d731d78ee6351062377cc352f9eeb7f749) <code>google-modules: soc/gs: vh: Import the vendor scheduler from seventeen</code>
395. [6597dd0e](https://github.com/sidharthify/android_kernel_google_gs201/commit/6597dd0e05b7e0cf4672c94257fc0672642ac9c8) <code>google-modules: soc/gs: vh: Port the vendor scheduler to Linux 6.12</code>
396. [c6063201](https://github.com/sidharthify/android_kernel_google_gs201/commit/c60632019ab9807787674f224b4b36557726a79c) <code>gs201_defconfig: Enable the vendor scheduler</code>
397. [3a42342b](https://github.com/sidharthify/android_kernel_google_gs201/commit/3a42342bf798f5715d91405d99fbe28b6404f899) <code>google-modules: soc/gs: vh: preemptirq_long: Drop the sysctl table sentinel</code>
398. [1a9e307d](https://github.com/sidharthify/android_kernel_google_gs201/commit/1a9e307d7f0be1722ff0ca13f98dc075c0993030) <code>google-modules: soc/gs: vh: Don&#x27;t make delayed tasks the next buddy</code>
399. [f98e7fde](https://github.com/sidharthify/android_kernel_google_gs201/commit/f98e7fdedd4793bfcad104fbe05010980bd0921d) <code>google-modules: soc/gs: pcie: Keep routine link-up messages out of dmesg</code>
400. [7cb4c808](https://github.com/sidharthify/android_kernel_google_gs201/commit/7cb4c808dd3f82e334f2a153b298017711d846d1) <code>usb: typec: tcpm: Add a getter for the partner&#x27;s source capabilities</code>
401. [83c2c0c6](https://github.com/sidharthify/android_kernel_google_gs201/commit/83c2c0c6523202ef2c1782c466640cf97dcb72a5) <code>google-modules: soc/gs: tcpci_max77759: Get the partner source caps from TCPM</code>
402. [892115c8](https://github.com/sidharthify/android_kernel_google_gs201/commit/892115c8b98c8c9fc2b47859561174044c55a52d) <code>google-modules: bms: pca9468: Don&#x27;t restart DC without fv_uv and cc_max</code>
403. [6ca1309a](https://github.com/sidharthify/android_kernel_google_gs201/commit/6ca1309a150b0d567dd3a072a10a876316612235) <code>google-modules: bms: google_cpm: Drop the DC mode vote when a ping takes DC offline</code>
404. [c547167c](https://github.com/sidharthify/android_kernel_google_gs201/commit/c547167c9a4973cac4cd9d5f8ee8b65063731d88) <code>google-modules: soc/gs: xhci-exynos: Add the USB audio offload ops</code>
405. [29008f4c](https://github.com/sidharthify/android_kernel_google_gs201/commit/29008f4cd96518c85c9a6aa822e0427db0bdaa75) <code>google-modules: aoc: Use the sound/usb platform ops for USB audio offload</code>
406. [0224ca01](https://github.com/sidharthify/android_kernel_google_gs201/commit/0224ca015a5cb909aa479108ea2f0caf2af4f3fa) <code>google-modules: aoc: usb: Clear offload_data when offload init fails</code>
