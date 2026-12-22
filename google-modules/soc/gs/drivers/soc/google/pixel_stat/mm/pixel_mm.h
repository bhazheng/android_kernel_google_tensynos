/* SPDX-License-Identifier: GPL-2.0 */
#ifndef GS_PIXEL_MM_H
#define GS_PIXEL_MM_H

#include <linux/mm.h>

void vh_rmqueue_mod(void *data, struct zone *preferred_zone,
		struct zone *zone, unsigned int order, gfp_t gfp_flags,
		unsigned int alloc_flags, int migratetype);
int pixel_mm_sysfs(void);
void vh_pagecache_get_page_mod(void *data,
		struct address_space *mapping, pgoff_t index,
		int fgp_flags, gfp_t gfp_mask, struct page *page);

#endif
