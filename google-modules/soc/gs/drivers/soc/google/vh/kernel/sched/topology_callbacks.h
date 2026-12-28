/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _VH_TOPOLOGY_CALLBACKS_H
#define _VH_TOPOLOGY_CALLBACKS_H

#include <linux/sched.h>

/* topology.c */
void vh_arch_set_freq_scale_pixel_mod(void *data, const struct cpumask *cpus,
                                      unsigned long freq,
                                      unsigned long max, unsigned long *scale);
void android_vh_use_amu_fie_pixel_mod(void* data, bool *use_amu_fie);

#endif /* _VH_TOPOLOGY_CALLBACKS_H */
