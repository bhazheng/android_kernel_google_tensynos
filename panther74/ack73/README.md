# Panther ACK 7.4 Patch Series Catalog

Total patches: **205** (`0001` to `0205`, zero gaps, LF line endings, valid `git am` headers, every patch has a commit title and description).

Apply order is defined by [series](series). The table below indexes every patch by subsystem category.

## Panther boot and runtime fixes (11)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0195 | `0195-arm64-dts-gs201-fix-GPS-and-Bluetooth-wake-pin-setup.patch` | arm64: dts: gs201: fix GPS and Bluetooth wake pin setup | 2 |
| 0196 | `0196-devfreq-gs-wait-for-each-memory-latency-monitor-befo.patch` | devfreq: gs: wait for each memory latency monitor before probe | 3 |
| 0197 | `0197-nfc-st21nfc-serialize-PIDLE-sampling-and-state-chang.patch` | nfc: st21nfc: serialize PIDLE sampling and state changes | 1 |
| 0198 | `0198-google-use-typed-OF-properties-and-preserve-probe-de.patch` | google: use typed OF properties and preserve probe deferral | 5 |
| 0199 | `0199-PCI-exynos-distinguish-optional-board-resources-from.patch` | PCI: exynos: distinguish optional board resources from setup failures | 1 |
| 0200 | `0200-arm64-dts-gs201-match-debug-devices-to-available-har.patch` | arm64: dts: gs201: match debug devices to available hardware | 2 |
| 0201 | `0201-arm64-dts-gs201-correct-the-WLAN-wake-pin-on-GPA6.patch` | arm64: dts: gs201: correct the WLAN wake pin on GPA6 | 1 |
| 0202 | `0202-drm-samsung-stop-vblank-before-releasing-the-TE-inte.patch` | drm: samsung: stop vblank before releasing the TE interrupt | 2 |
| 0203 | `0203-spi-match-GPS-and-touch-aliases-and-use-the-default-.patch` | spi: match GPS and touch aliases and use the default GPS pin state | 2 |
| 0204 | `0204-soc-google-initialize-secure-logging-only-when-EL3-s.patch` | soc: google: initialize secure logging only when EL3 supports it | 1 |
| 0205 | `0205-gpu-exynos-use-system_percpu_wq-for-G2D-QoS-release.patch` | gpu: exynos: use system_percpu_wq for G2D QoS release | 1 |

## Pass 4 (12)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0183 | `0183-gpu-mali-correct-CSF-queue-and-clock-lifetimes.patch` | gpu: mali: correct CSF queue and clock lifetimes | 3 |
| 0184 | `0184-drm-input-correct-panel-framebuffer-and-touch-cleanu.patch` | drm: input: correct panel, framebuffer and touch cleanup | 8 |
| 0185 | `0185-power-bms-synchronize-charger-and-fuel-gauge-removal.patch` | power: bms: synchronize charger and fuel gauge removal | 16 |
| 0186 | `0186-soc-google-correct-G2D-runtime-PM-and-TPU-constraint.patch` | soc: google: correct G2D runtime PM and TPU constraints | 14 |
| 0187 | `0187-soc-gs-balance-USB-PHY-serial-and-regulator-resource.patch` | soc: gs: balance USB PHY, serial and regulator resources | 14 |
| 0188 | `0188-aoc-audio-correct-stream-and-haptic-resource-handlin.patch` | aoc: audio: correct stream and haptic resource handling | 10 |
| 0189 | `0189-google-update-Trusty-and-LWIS-request-handling.patch` | google: update Trusty and LWIS request handling | 8 |
| 0190 | `0190-wireless-correct-NFC-teardown-and-FiRa-state-handlin.patch` | wireless: correct NFC teardown and FiRa state handling | 6 |
| 0191 | `0191-google-restore-charger-helper-declarations-and-mark-.patch` | google: restore charger helper declarations and mark debug state optional | 3 |
| 0192 | `0192-iommu-samsung-keep-pre-probe-resources-on-the-provid.patch` | iommu: samsung: keep pre-probe resources on the provider | 1 |
| 0193 | `0193-soc-gs-handle-clock-deferral-and-limit-USB-wake-chan.patch` | soc: gs: handle clock deferral and limit USB wake changes to the notified device | 3 |
| 0194 | `0194-usb-xhci-exynos-scope-USB-notifications-and-hold-chi.patch` | usb: xhci-exynos: scope USB notifications and hold child references | 1 |

## Accelerators (EdgeTPU, GXP) & Trusty (8)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0029 | `0029-gxp-adapt-GS201-coprocessor-and-GCIP-interfaces.patch` | gxp: adapt GS201 coprocessor and GCIP interfaces | 7 |
| 0037 | `0037-trusty-update-driver-interfaces-for-ACK-7.3.patch` | trusty: update driver interfaces for ACK 7.3 | 2 |
| 0050 | `0050-gxp-make-fence-release-safe-for-atomic-context.patch` | gxp: make fence release safe for atomic context | 4 |
| 0052 | `0052-edgetpu-separate-fence-release-from-group-mutex.patch` | edgetpu: separate fence release from group mutex | 3 |
| 0114 | `0114-gxp-release-debugfs-lookup-references.patch` | gxp: release debugfs lookup references | 6 |
| 0126 | `0126-gxp-serialize-power-workqueue-teardown.patch` | gxp: serialize power workqueue teardown | 1 |
| 0148 | `0148-edgetpu-gxp-fix-mailbox-deadlock-OOB-ARM64-ordering-.patch` | edgetpu: gxp: fix mailbox deadlock/OOB/ARM64 ordering, dmabuf unlocked API, and pin fast path | 9 |
| 0173 | `0173-soc-google-gxp-edgetpu-fix-GCIP-IOMMU-KCI-fence-race.patch` | soc: google: gxp: edgetpu: fix GCIP IOMMU/KCI/fence races, EdgeTPU sync/KCI ordering, and GSA/media bugs | 18 |

## Audio (AoC), Amplifiers & USB (16)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0005 | `0005-usb-tcpm-expose-partner-source-capabilities.patch` | usb: tcpm: expose partner source capabilities | 2 |
| 0014 | `0014-usb-typec-update-Google-controller-and-charging-driv.patch` | usb: typec: update Google controller and charging drivers | 9 |
| 0018 | `0018-ASoC-update-Google-amplifier-component-and-DAPM-call.patch` | ASoC: update Google amplifier component and DAPM calls | 5 |
| 0019 | `0019-ASoC-aoc-adapt-PCM-compressed-audio-and-reset-handli.patch` | ASoC: aoc: adapt PCM, compressed audio and reset handling | 11 |
| 0020 | `0020-usb-aoc-adapt-xHCI-ring-accounting-and-device-matchi.patch` | usb: aoc: adapt xHCI ring accounting and device matching | 2 |
| 0040 | `0040-ASoC-google-drop-oneshot-from-primary-IRQ-handlers.patch` | ASoC: google: drop oneshot from primary IRQ handlers | 3 |
| 0041 | `0041-aoc-describe-modules-for-modpost.patch` | aoc: describe modules for modpost | 7 |
| 0048 | `0048-usb-core-preserve-reset-resume-across-AoC-bypass.patch` | usb: core: preserve reset resume across AoC bypass | 1 |
| 0055 | `0055-aoc-unwind-channel-registration-on-demux-thread-failure.patch` | aoc: unwind channel registration on demux thread failure | 1 |
| 0107 | `0107-aoc-check-prvdata-allocation.patch` | aoc: check allocation in aoc_control_dev probe | 1 |
| 0108 | `0108-usb-check-xhci-exynos-allocation.patch` | usb: check allocation in xhci-exynos probe | 1 |
| 0116 | `0116-aoc-avoid-redundant-workqueue-flush.patch` | aoc: avoid flushing workqueues twice during teardown | 3 |
| 0134 | `0134-mailbox-raise-TX-queue-and-quiet-AoC-probe-logs.patch` | mailbox/aoc: quiet boot-time queue-overflow and probe log floods | 3 |
| 0147 | `0147-aoc-fix-ARM64-IPC-read-barrier-service-bounds-NULL-d.patch` | aoc: fix ARM64 IPC read barrier, service bounds/NULL derefs, aocc_read race, and ALSA teardown | 6 |
| 0165 | `0165-aoc-amplifiers-fix-AoC-ION-mmap-write-security-bugs-.patch` | aoc: amplifiers: fix AoC ION/mmap/write security bugs, audiometrics panic/OOB, and codec bounds | 13 |
| 0182 | `0182-aoc-input-uwb-fix-AoC-DRAM-ioremap-and-ALSA-control-.patch` | aoc: input: uwb: fix AoC DRAM ioremap and ALSA control/capture, VL53L1 setup/teardown, and DW3000 UWB bounds/CIR | 4 |

## Battery, Charging, BCL & Regulators (12)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0021 | `0021-power-supply-port-Google-battery-and-charger-interfa.patch` | power: supply: port Google battery and charger interfaces | 21 |
| 0022 | `0022-power-google-align-mitigation-callbacks-and-reboot-h.patch` | power: google: align mitigation callbacks and reboot helpers | 5 |
| 0053 | `0053-mfd-slg5100x-drain-timeout-work-before-lock-teardown.patch` | mfd: slg5100x: drain timeout work before lock teardown | 2 |
| 0057 | `0057-power-supply-google-keep-borrowed-OF-nodes-alive.patch` | power: supply: google: keep borrowed OF nodes alive | 8 |
| 0119 | `0119-regulator-slg51000-order-IRQ-and-workqueue-lifetime.patch` | regulator: slg51000: initialize work before requesting the IRQ | 1 |
| 0120 | `0120-regulator-slg51002-order-IRQ-and-workqueue-lifetime.patch` | regulator: slg51002: initialize work before requesting the IRQ | 1 |
| 0131 | `0131-bms-handle-transient-suspend-power-supply-errors.patch` | power: bms: handle transient suspend power-supply errors quietly | 3 |
| 0132 | `0132-power-bms-balance-borrowed-OF-node-references.patch` | power: bms: balance borrowed OF node references | 2 |
| 0142 | `0142-wifi-bms-fix-bcmdhd-cpuhp-TX-leak-TDLS-hot-path-and-.patch` | wifi: bms: fix bcmdhd cpuhp/TX leak/TDLS hot path and gbms_storage cache lookup | 7 |
| 0162 | `0162-power-bms-fix-BCL-QoS-over-throttling-list-locking-l.patch` | power: bms: fix BCL QoS over-throttling/list locking, logbuffer UAF, and PMIC/UIC/FG bugs | 8 |
| 0170 | `0170-power-bms-usb-fix-stack-overflows-init-mutex-races-t.patch` | power: bms: usb: fix stack overflows, init mutex races, teardown UAFs, Linux 7.4 class_create, and TCPCI RX handling | 8 |
| 0178 | `0178-power-bms-amplifiers-fix-cs40l26-sysfs-slab-corrupti.patch` | power: bms: amplifiers: fix cs40l26-sysfs slab corruption/overflows, max1720x/hl7132/p9221/i2cm UAFs, and BCL sysfs | 11 |

## Build & Kbuild (3)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0001 | `0001-kbuild-integrate-GS201-Google-modules-into-ACK.patch` | kbuild: integrate GS201 Google modules into ACK | 2 |
| 0002 | `0002-kbuild-propagate-options-and-flags-for-vendor-subdir.patch` | kbuild: propagate options and flags for vendor subdirectories | 1 |
| 0026 | `0026-gpu-mali-adapt-Kbuild-memory-mapping-and-Pixel-SSCD.patch` | gpu: mali: adapt Kbuild, memory mapping and Pixel SSCD | 20 |

## Camera (LWIS) & Video (MFC/BigWave) (9)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0016 | `0016-media-port-MFC-queues-controls-and-video-interfaces.patch` | media: port MFC queues, controls and video interfaces | 13 |
| 0030 | `0030-media-lwis-update-DMA-fences-worker-names-and-buffer.patch` | media: lwis: update DMA fences, worker names and buffer handling | 8 |
| 0039 | `0039-media-lwis-share-camera-i2c-clients.patch` | media: lwis: distinguish borrowed and owned camera I2C clients | 2 |
| 0049 | `0049-media-lwis-initialize-locks-and-timers-before-use.patch` | media: lwis: initialize locks and timers before use | 3 |
| 0077 | `0077-media-smfc-use-video_drvdata-in-smfc_v4l2_querycap.patch` | media: smfc: use video_drvdata() in smfc_v4l2_querycap | 1 |
| 0090 | `0090-media-smfc-recover-ioctl-context-from-the-open-file.patch` | media: smfc: recover ioctl context from the open file | 1 |
| 0127 | `0127-mfc-serialize-workqueue-and-timer-teardown.patch` | mfc: serialize workqueue and timer teardown | 9 |
| 0150 | `0150-media-lwis-fix-high-prio-NULL-deref-free_irq-under-s.patch` | media: lwis: fix high-prio NULL deref, free_irq under spinlock, fence UAF, and buffer NULL deref | 4 |
| 0166 | `0166-media-lwis-peripherals-fix-LWIS-MFC-BigWave-GXP-TPU-.patch` | media: lwis: peripherals: fix LWIS/MFC/BigWave/GXP/TPU and Trusty/GPS/NFC/BT/FP/UWB bugs | 20 |

## Connectivity (GPS, UWB, NFC, BT) (7)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0033 | `0033-uwb-dw3000-share-chip-declarations-and-fix-HRP-test-.patch` | uwb: dw3000: share chip declarations and fix HRP test parameters | 10 |
| 0034 | `0034-uwb-mcps802154-declare-shared-MAC-callbacks-and-loca.patch` | uwb: mcps802154: declare shared MAC callbacks and localize helpers | 11 |
| 0038 | `0038-gps-broadcom-keep-local-SPI-and-BBD-helpers-private.patch` | gps: broadcom: keep local SPI and BBD helpers private | 2 |
| 0121 | `0121-gps-bbd-avoid-redundant-stat-queue-drain.patch` | gps: bbd: avoid a second drain of the statistics queue | 1 |
| 0122 | `0122-gps-serialize-RX-TX-enqueue-and-teardown.patch` | gps: serialize RX and TX submission with queue teardown | 1 |
| 0123 | `0123-gps-release-BBD-device-and-notifier.patch` | gps: pass the BBD instance to cleanup and release the minor range | 3 |
| 0124 | `0124-gps-publish-ttyBCM-after-setup.patch` | gps: publish ttyBCM after setup and unwind failed probes | 2 |

## Core ACK, MM & Android Hooks (7)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0003 | `0003-android-restore-GS201-lockup-and-USB-power-hooks.patch` | android: restore GS201 lockup and USB power hooks | 6 |
| 0004 | `0004-trace-restore-the-clock-event-used-by-GS201.patch` | trace: restore the clock event used by GS201 | 2 |
| 0013 | `0013-mm-pixel_stat-share-hook-and-sysfs-declarations.patch` | mm: pixel_stat: share hook and sysfs declarations | 8 |
| 0075 | `0075-sys-report-LTS-uname-release-to-Android-17-netbpfload.patch` | sys: report LTS uname release to Android 17 netbpfload | 1 |
| 0093 | `0093-android-wrapfd-adapt-pinned-registration-for-7.4.patch` | android: wrapfd: honor pinned registration and Rust 1.88 pointer APIs | 2 |
| 0098 | `0098-mm-page_alloc-disable-watermark-boosting-by-default.patch` | mm: Disable watermark boosting by default | 1 |
| 0099 | `0099-mm-compaction-disable-proactive-compaction-by-default.patch` | mm: Disable proactive compaction by default | 1 |

## Devfreq, Thermal & ACPM (15)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0028 | `0028-edgetpu-update-Janeiro-thermal-and-driver-interfaces.patch` | edgetpu: update Janeiro thermal and driver interfaces | 4 |
| 0061 | `0061-pinctrl-samsung-implement-get_direction-and-clean-me.patch` | devfreq: memlat: clean dynamic OPPs on probe defer | 1 |
| 0067 | `0067-soc-google-share-the-thermal-frequency-cap-prototype.patch` | soc: google: share the thermal frequency cap prototype | 2 |
| 0082 | `0082-devfreq-google-use-cached-old_freq-for-ACPM-devfreq-domains.patch` | devfreq: google: use cached old_freq for ACPM devfreq domains | 1 |
| 0083 | `0083-gs201-harden-edgetpu-pm-usb-offload-smfc-qbuf-and-gcip-thermal.patch` | gs201: harden edgetpu PM, USB audio offload, smfc qbuf, and gcip thermal | 4 |
| 0094 | `0094-thermal-separate-GS-ACPM-plugin-from-Exynos-TMU.patch` | thermal: separate the GS ACPM plugin from the upstream Exynos TMU | 2 |
| 0102 | `0102-devfreq-google-release-lock-on-time-in-state-errors.patch` | devfreq: google: release the lock on time_in_state errors | 1 |
| 0103 | `0103-devfreq-google-reuse-validated-OPP-index.patch` | devfreq: google: reuse the previous OPP index for accounting | 1 |
| 0106 | `0106-devfreq-google-protect-memlat-votes-and-skip-unused-lookups.patch` | devfreq: google: protect idle votes and skip unused MIF lookups | 3 |
| 0110 | `0110-thermal-google-check-power-actor-result.patch` | thermal: google: check the power actor result | 1 |
| 0111 | `0111-devfreq-google-check-QoS-parse-status.patch` | devfreq: google: handle kstrtou32 results correctly | 1 |
| 0133 | `0133-edgetpu-apply-thermal-user-vote-updates.patch` | edgetpu: apply thermal user_vote updates on modern kernels | 1 |
| 0136 | `0136-devfreq-google-harden-arm-memlat-mon-idle-ordering-d.patch` | devfreq: google: harden arm-memlat-mon idle ordering, div-by-zero, and hotplug lookup | 1 |
| 0140 | `0140-devfreq-thermal-google-fix-embedded-kfree-lost-wakeu.patch` | devfreq: thermal: google: fix embedded kfree, lost wakeup, SPMIC loop, and cooling OOB | 6 |
| 0180 | `0180-soc-google-devfreq-cpufreq-fix-gs-devfreq-exynos-acm.patch` | soc: google: devfreq: cpufreq: fix gs-devfreq/exynos-acme sysfs overflows, OOB, PM refcount leaks, and pd-dbg/ramoops | 7 |

## Device Tree & Pinctrl (9)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0006 | `0006-arm64-dts-correct-GS201-S2MPU-address-and-PCIe-inter.patch` | arm64: dts: correct GS201 S2MPU address and PCIe interrupt cells | 2 |
| 0056 | `0056-pinctrl-slg5100x-resolve-GPIO-and-pinctrl-siblings-locally.patch` | pinctrl: slg5100x: resolve GPIO and pinctrl siblings locally | 2 |
| 0059 | `0059-arm64-dts-gs201-remove-unused-child-address-cells.patch` | arm64: dts: gs201: remove unused child address cells | 3 |
| 0060 | `0060-arm64-dts-gs201-simplify-single-USB-C-graph-endpoints.patch` | arm64: dts: gs201: simplify single USB-C graph endpoints | 1 |
| 0063 | `0063-gs201-fix-spi-cs-gpio-pinctrl-get-direction-and-s2mp.patch` | gs201: drop unused SPI controller-data cs-gpio, add GSA-safe pinctrl get_direction, fix s2mpg12-key alias | 4 |
| 0073 | `0073-arm64-dts-gs201-align-node-unit-addresses-with-reg.patch` | arm64: dts: gs201: align node unit addresses with reg properties | 36 |
| 0074 | `0074-arm64-dts-gs201-separate-shared-TMU-syscon-and-USI.patch` | arm64: dts: gs201: separate shared TMU, syscon and unused USI addresses | 5 |
| 0076 | `0076-of-platform-preserve-GS201-acpm_mfd_bus-and-TMU-sysfs.patch` | of: platform: preserve GS201 acpm_mfd_bus and TMU sysfs paths | 1 |
| 0154 | `0154-soc-gs-adapt-pinctrl-samsung-i2c-exynos5-and-dts-shared-gpios-for-7.4.patch` | google-modules: soc/gs: adapt pinctrl-samsung, i2c-exynos5, and audio DTS shared GPIOs for Linux 7.4 | 6 |

## Display & DRM (8)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0023 | `0023-drm-exynos-port-atomic-commits-GEM-and-fence-handlin.patch` | drm: exynos: port atomic commits, GEM and fence handling | 18 |
| 0024 | `0024-drm-google-update-panel-and-connector-interfaces.patch` | drm: google: update panel and connector interfaces | 9 |
| 0025 | `0025-drm-samsung-update-panel-registration-and-backlight-.patch` | drm: samsung: update panel registration and backlight state | 8 |
| 0143 | `0143-drm-exynos-fix-double-free-dma_buf-UAF-OOB-and-BTS-u.patch` | drm: exynos: fix double-free, dma_buf UAF, OOB, and BTS u64 overflow | 11 |
| 0155 | `0155-display-samsung-use-drm_panel-bridge-and-handoff-reset-gpio-output.patch` | google-modules: display: use drm_panel embedded bridge and set reset_gpio output on handoff | 2 |
| 0160 | `0160-drm-samsung-fix-DECON-DSIM-GEM-BTS-resource-leaks-lo.patch` | drm: samsung: fix DECON/DSIM/GEM/BTS resource leaks, locks, and hibernation churn | 6 |
| 0168 | `0168-drm-samsung-fix-panel-samsung-drv-Linux-7.4-bridge-r.patch` | drm: samsung: fix panel-samsung-drv Linux 7.4 bridge refcount, atomic check, vblank stack copy, and DQE/DPP/WB leaks | 4 |
| 0176 | `0176-drm-samsung-gs_panel-adapt-DSIM-gs_panel-to-Linux-7..patch` | drm: samsung: gs_panel: adapt DSIM/gs_panel to Linux 7.4 bridge refcounting and fix DECON/DPP ioremap and DT leaks | 5 |

## GPU (Mali & Pixel) (15)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0015 | `0015-gpu-exynos-update-G2D-fence-handling.patch` | gpu: exynos: update G2D fence handling | 3 |
| 0027 | `0027-gpu-mali-keep-GPU-pages-on-the-Android-non-migrating.patch` | gpu: mali: keep GPU pages on the Android non-migrating path | 2 |
| 0051 | `0051-gpu-g2d-respect-DMA-fence-lifetime-rules.patch` | gpu: g2d: respect DMA fence lifetime rules | 2 |
| 0087 | `0087-google-modules-adapt-BMS-DRM-Mali-bcmdhd4389-and-mman-for-Linux-7.4.patch` | google-modules: adapt BMS, DRM, Mali, bcmdhd4389, and mman.h for Linux 7.4 | 16 |
| 0088 | `0088-gpu-mali-clear-DMA-metadata-before-page-release.patch` | gpu: mali: clear DMA metadata before page release | 1 |
| 0104 | `0104-gpu-pixel-avoid-PID-lookup-and-balance-context-counts.patch` | gpu: pixel: read the creator UID directly and synchronize context counts | 3 |
| 0105 | `0105-gpu-pixel-unwind-partial-context-setup.patch` | gpu: pixel: unwind partial context setup | 1 |
| 0118 | `0118-gpu-pixel-use-task-uid-for-priority-requests.patch` | gpu: pixel: read the priority request UID with task_uid | 1 |
| 0125 | `0125-gpu-mali-serialize-deferred-pool-workqueue-teardown.patch` | gpu: mali: serialize deferred pool workqueue teardown | 2 |
| 0139 | `0139-gpu-pixel-fix-mutex-leak-div-by-zero-shift-overflow-.patch` | gpu: pixel: fix mutex leak, div-by-zero, shift overflow, and MGM/SLC/QoS hot paths | 9 |
| 0152 | `0152-gpu-lwis-add-linux-7.4-mali-tracking-vma-pfnmap-and-lwis-shared-gpio.patch` | google-modules: gpu/lwis: add Linux 7.4 Mali tracking VMA VM_PFNMAP and LWIS shared GPIO output ordering | 2 |
| 0153 | `0153-gs201-bms-gpu-fix-little-em-cpm-hl7132-and-gpu-metrics-rate.patch` | google-modules: gs201/bms/gpu: fix LITTLE CPU EM, CPM fcc_retries, HL7132 IRQ error path, and GPU metrics rate | 4 |
| 0159 | `0159-gpu-mali-fix-tiler-heap-kswapd-stall-mem-pool-lock-r.patch` | gpu: mali: fix tiler heap kswapd stall, mem pool lock/reclaim, and pixel DVFS/SLC bugs | 8 |
| 0167 | `0167-gpu-mali-fix-vmap-migration-slice-MMU-rollback-args-.patch` | gpu: mali: fix vmap migration slice, MMU rollback args/locks, CSF kthread spin, and SLC/uevent bugs | 6 |
| 0175 | `0175-gpu-mali-fix-CSF-firmware-bounds-unaligned-delay-kba.patch` | gpu: mali: fix CSF firmware bounds/unaligned/delay, kbase_sync_single kunmap, PM reset hrtimer, and sysfs locks | 5 |

## Modem (CPIF), PCIe & IOMMU (12)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0008 | `0008-PCI-exynos-update-DesignWare-host-and-MSI-integratio.patch` | PCI: exynos: update DesignWare host and MSI integration | 1 |
| 0009 | `0009-iommu-adapt-Samsung-paging-domains-and-DMA-interface.patch` | iommu: adapt Samsung paging domains and DMA interfaces | 5 |
| 0012 | `0012-net-cpif-port-modem-transport-NAPI-and-control-inter.patch` | net: cpif: port modem transport, NAPI and control interfaces | 18 |
| 0045 | `0045-PCI-exynos-unwind-mapped-DMA-ranges-before-release.patch` | PCI: exynos: unwind mapped DMA ranges before release | 2 |
| 0046 | `0046-net-cpif-drain-the-page-fragment-cache-after-map-failure.patch` | net: cpif: drain the page fragment cache after map failure | 1 |
| 0047 | `0047-iommu-samsung-balance-attach-rollback-and-blocked-domains.patch` | iommu: samsung: balance attach rollback and blocked domains | 1 |
| 0109 | `0109-cpif-check-s51xx-pcie-allocation.patch` | cpif: check allocation in s51xx_pcie probe | 1 |
| 0145 | `0145-iommu-pcie-exynos-fix-gen_pool_free-arg-lv2entcnt-do.patch` | iommu: pcie: exynos: fix gen_pool_free arg, lv2entcnt double-inc, OOB, and NULL derefs | 3 |
| 0146 | `0146-net-cpif-fix-page-IOMMU-leaks-TX-bounds-NULL-deref-a.patch` | net: cpif: fix page/IOMMU leaks, TX bounds/NULL deref, and smp_wmb hot path | 5 |
| 0149 | `0149-media-video-fix-MFC-Linux-7.4-iommu_map_sg-check-__f.patch` | media: video: fix MFC Linux 7.4 iommu_map_sg check, __ffs(0), clock UAF, and BigWave deadlock/OOB | 7 |
| 0171 | `0171-soc-google-fix-i2c-exynos5-pinctrl-MFD-PCIe-RC-and-C.patch` | soc: google: fix i2c-exynos5, pinctrl, MFD, PCIe RC, and CPIF Linux 7.4 bugs and hot-path stalls | 11 |
| 0181 | `0181-soc-google-cpif-dma-spi-phy-fix-DIT-BTL-USB-PHY-iore.patch` | soc: google: cpif: dma: spi: phy: fix DIT/BTL, USB PHY ioremap, PL330 cyclic/locks, SPI s3c64xx, and TCPCI msleep | 7 |

## Scheduler, Pixel EM & CPU PM (20)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0058 | `0058-cpufreq-inet-expose-tracepoint-declarations-to-genksyms.patch` | cpufreq: inet: expose tracepoint declarations to genksyms | 2 |
| 0062 | `0062-gs201-clean-early-boot-cpufreq-memlat-of-cpm-and-fg.patch` | gs201: clean early boot cpufreq, memlat softdep, OF props, cpm debugfs, and fg refcounts | 7 |
| 0064 | `0064-sched-expand-task_struct-vendor-data-array-for-GS201.patch` | sched: expand task_struct android_vendor_data1 for GS201 vh_sched | 2 |
| 0065 | `0065-soc-google-vh-adapt-vh_sched-sched_tp-pixel_em-and-p.patch` | soc: google: vh: adapt vh_sched, sched_tp, pixel_em, and preemptirq_long to ACK 7.3 | 13 |
| 0066 | `0066-sched-fair-export-cpu-util-cfs-for-GS201.patch` | sched/fair: export cpu_util_cfs for the GS201 frequency governor | 1 |
| 0068 | `0068-soc-google-check-scheduler-hook-prototypes-across-files.patch` | soc: google: check scheduler hook prototypes across files | 15 |
| 0080 | `0080-sched-core-export-__sched_proxy_exec-for-vh_sched.patch` | sched/core: export __sched_proxy_exec for GS201 vh_sched | 1 |
| 0081 | `0081-soc-google-vh-fix-pmu_poll_disable-get_ev_data-and-uclamp-filters.patch` | soc: google: vh: fix pmu_poll_disable, get_ev_data ABI, and uclamp filters | 3 |
| 0086 | `0086-gs201-adapt-PCIe-DMA-SLG5100x-and-vh_sched-for-Linux-7.4.patch` | gs201: adapt PCIe, DMA, SLG5100x, and vh_sched for Linux 7.4 | 9 |
| 0095 | `0095-sched-use-typed-HRTICK-feature-test.patch` | sched: use the typed HRTICK branch for the Pixel procfs read | 1 |
| 0100 | `0100-sched-skip-unused-RT-backup-scan.patch` | sched: skip the unused RT backup scan when tracing is off | 1 |
| 0129 | `0129-soc-google-vh-fix-idle-PMU-counters-and-sampling.patch` | soc: google: vh: fix idle PMU counter sampling and zero-delta handling | 2 |
| 0135 | `0135-soc-google-vh-skip-unused-RT-backup-mask-and-filter-.patch` | soc: google: vh: skip unused RT backup mask and filter PI-boosted CFS tasks | 1 |
| 0137 | `0137-soc-google-vh-fix-Linux-7.4-sched-feature-key-h_curr.patch` | soc: google: vh: fix Linux 7.4 sched feature key, h_curr, and hot-path clamps | 5 |
| 0138 | `0138-soc-google-cpupm-fix-find_ip-OOB-skip-idle-profiling.patch` | soc: google: cpupm: fix find_ip OOB, skip idle profiling when off, and avoid idle IPIs | 1 |
| 0151 | `0151-soc-google-vh-include-topology-hook-header-and-pass-.patch` | soc: google: vh: include topology hook header and pass exec_ctx to cpupri_find_fitness | 2 |
| 0156 | `0156-soc-google-vh-skip-thermal-freq-cap-lookup-when-unset.patch` | soc: google: vh: skip thermal freq cap lookup when cap frequency is unset | 1 |
| 0157 | `0157-soc-google-vh-fix-pixel_em-publish-order-vh_sched-ra.patch` | soc: google: vh: fix pixel_em publish order, vh_sched races/locks, and perf_metrics | 7 |
| 0158 | `0158-soc-google-fix-ACPM-IPC-cpupm-power-domain-thermal-c.patch` | soc: google: fix ACPM IPC, cpupm, power-domain, thermal cooling, devfreq, and dma-buf shrinkers | 13 |
| 0177 | `0177-soc-google-vh-fix-procfs_node-sleep-in-RCU-affinity-.patch` | soc: google: vh: fix procfs_node sleep-in-RCU affinity, dump_task UAF, ADPF NULL deref, and uclamp div-by-zero | 1 |

## SoC & Platform Drivers (15)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0010 | `0010-soc-google-update-clock-cooling-and-frequency-callba.patch` | soc: google: update clock, cooling and frequency callbacks | 15 |
| 0011 | `0011-soc-google-adapt-power-management-and-debug-drivers.patch` | soc: google: adapt power management and debug drivers | 15 |
| 0017 | `0017-gs201-update-pin-control-input-and-peripheral-driver.patch` | gs201: update pin control, input and peripheral drivers | 18 |
| 0042 | `0042-soc-google-describe-modules-for-modpost.patch` | soc: google: describe modules for modpost | 23 |
| 0043 | `0043-google-GPU-GCIP-and-audio-describe-modules-for-modpos.patch` | google: GPU, GCIP and audio: describe modules for modpost | 5 |
| 0069 | `0069-soc-google-follow-flat-EEVDF-selection-and-donor-priority.patch` | soc: google: follow flat EEVDF selection and donor priority | 1 |
| 0070 | `0070-soc-google-respect-ACK-proxy-execution-in-RT-placement.patch` | soc: google: respect ACK proxy execution in RT placement | 2 |
| 0071 | `0071-soc-google-skip-detached-RT-load-on-repeat-migration.patch` | soc: google: skip detached RT load on repeat migration | 1 |
| 0072 | `0072-soc-google-debug-snapshot-match-reserved-memory-items.patch` | soc: google: debug-snapshot: match reserved memory items by node name | 1 |
| 0078 | `0078-soc-google-exynos-pd-sync-genpd-state-to-power-off-unused-domains.patch` | soc: google: exynos-pd: call of_genpd_sync_state() in dev_sync_state | 1 |
| 0101 | `0101-soc-google-build-RT-backup-mask-during-selection.patch` | soc: google: build the RT backup mask during CPU selection | 1 |
| 0115 | `0115-soc-release-debugfs-lookup-references.patch` | soc: release debugfs lookup references | 3 |
| 0117 | `0117-gs201-avoid-redundant-workqueue-flush.patch` | gs201: avoid flushing workqueues twice during teardown | 2 |
| 0130 | `0130-i2c-exynos5-demote-NACK-wakeup-logging.patch` | i2c: exynos5: demote expected NO ACK wakeup logging | 1 |
| 0174 | `0174-soc-google-amplifiers-fix-bbdpl-PAN-write-init-gsc-s.patch` | soc: google: amplifiers: fix bbdpl PAN/write/init, gsc-spi locking, gf_spi double-free, pixel_stat/debug, and cs40l26 | 12 |

## Storage (UFS) (5)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0007 | `0007-scsi-ufs-adapt-Exynos-variant-operations-to-ACK-7.3.patch` | scsi: ufs: adapt Exynos variant operations to ACK 7.3 | 3 |
| 0085 | `0085-scsi-ufs-adapt-GS201-UFS-and-ufshcd-priv-for-Linux-7.4.patch` | scsi: ufs: adapt GS201 UFS and ufshcd-priv.h for Linux 7.4 | 2 |
| 0091 | `0091-ufs-restore-ACK-reserved-command-check.patch` | ufs: preserve ACK distinction between SCSI and reserved commands | 2 |
| 0141 | `0141-scsi-ufs-fix-pixel-avg-div-by-zero-lane-typo-bitshif.patch` | scsi: ufs: fix pixel avg div-by-zero, lane typo, bitshift, and ioremap ERR_PTR check | 2 |
| 0164 | `0164-soc-google-harden-UFS-sysfs-nexus-CPIF-PCIe-BAR-L1.2.patch` | soc: google: harden UFS sysfs/nexus, CPIF PCIe BAR/L1.2, pKVM S2MPU, IOMMU, and DWC3 OTG | 6 |

## Touch, Haptics & Input (7)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0031 | `0031-input-focaltech-update-bridge-callbacks-and-test-dec.patch` | input: focaltech: update bridge callbacks and test declarations | 8 |
| 0032 | `0032-input-synaptics-use-atomic-bridges-and-avoid-macro-c.patch` | input: synaptics: use atomic bridges and avoid macro collisions | 5 |
| 0054 | `0054-input-cs40l26-drain-haptic-work-before-destroying-locks.patch` | input: cs40l26: drain haptic work before destroying locks | 1 |
| 0079 | `0079-input-goodixfp-enable-irq-wake-in-irq_setup.patch` | input: goodixfp: balance IRQ wake and propagate failures | 1 |
| 0144 | `0144-input-touch-fix-Synaptics-OOB-UAF-touch_offload-leak.patch` | input: touch: fix Synaptics OOB/UAF, touch_offload leaks, and FocalTech SPI hot path | 6 |
| 0161 | `0161-input-touch-fix-FocalTech-deadlock-SPI-OOB-busy-spin.patch` | input: touch: fix FocalTech deadlock/SPI OOB/busy-spin and TBN/offload lifecycle bugs | 4 |
| 0169 | `0169-input-touch-adapt-panel-bridge-detach-to-Linux-7.4-a.patch` | input: touch: adapt panel bridge detach to Linux 7.4 and eliminate per-IRQ workqueue flush in GTI | 3 |

## Wi-Fi (bcmdhd4389) (14)

| # | Patch | Commit Title | Files |
|---:|---|---|---:|
| 0035 | `0035-wifi-bcmdhd-update-timers-string-handling-and-build-.patch` | wifi: bcmdhd: update timers, string handling and build paths | 18 |
| 0036 | `0036-wifi-bcmdhd-update-cfg80211-callbacks-and-receive-ad.patch` | wifi: bcmdhd: update cfg80211 callbacks and receive address handling | 8 |
| 0044 | `0044-wifi-bcmdhd-guard-partially-initialized-detach-paths.patch` | wifi: bcmdhd: guard partially initialized detach paths | 3 |
| 0084 | `0084-wifi-bcmdhd-adapt-mgmt_tx-cookie-parameter-for-Linux-7.4.patch` | wifi: bcmdhd: adapt mgmt_tx cookie parameter for Linux 7.4 | 1 |
| 0089 | `0089-wifi-bcm4389-match-non-P2P-remain-on-channel-declaration.patch` | wifi: bcm4389: match non-P2P remain-on-channel declaration | 1 |
| 0092 | `0092-wifi-remove-unused-pairwise-locals.patch` | wifi: bcm4389: remove unused pairwise conversions | 1 |
| 0096 | `0096-bcmdhd-affine-dhd_dpc-kthread-to-CPUs-0-5-on-GS201.patch` | bcmdhd: Affine dhd_dpc kthread to CPUs 0-5 on GS201 | 2 |
| 0097 | `0097-bcmdhd-sleep-in-TASK_IDLE-in-dhd_runtimepm_state.patch` | bcmdhd: sleep in TASK_IDLE in dhd_runtimepm_state | 1 |
| 0112 | `0112-bcmdhd-balance-platform-registration-and-device-references.patch` | bcmdhd: track registered platform drivers and balance device references | 1 |
| 0113 | `0113-bcmdhd-use-native-FILS-length-and-negative-errors.patch` | bcmdhd: use the native FILS length and return negative errors | 1 |
| 0128 | `0128-wifi-bcmdhd-keep-PCI-state-saved-across-suspend.patch` | wifi: bcmdhd: keep PCI state saved across system suspend | 1 |
| 0163 | `0163-wifi-bcmdhd-fix-NAPI-completion-contract-RX-TX-bound.patch` | wifi: bcmdhd: fix NAPI completion contract, RX/TX bounds/leaks, and PCIe suspend/probe bugs | 4 |
| 0172 | `0172-wifi-bcmdhd-fix-usable-channel-bounds-advlog-truncat.patch` | wifi: bcmdhd: fix usable channel bounds, advlog truncation, TDLS flowring lookup, and ring pointer math | 3 |
| 0179 | `0179-wifi-bcmdhd-fix-msgbuf-spinlock-leak-unwinds-OOB-rea.patch` | wifi: bcmdhd: fix msgbuf spinlock-leak unwinds, OOB read, hrtimer UAF, PCIe inb_lock/flowring, and vendor/scan bounds | 7 |
