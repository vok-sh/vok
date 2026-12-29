// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0
#include "marker.h"
#include <sys/mman.h>
#include <unistd.h>

extern void *vok_block_alloc(uint64_t size);
extern void vok_block_free(void *block, uint64_t size);

enum { MARKER_BYTES = 48000 };

/* The first system page holds the slab header and stays resident. Probe the next page touched by this block. */
static void *marker_page(int64_t marker, long page_size) {
    uintptr_t next = (uintptr_t)marker + (uintptr_t)page_size;
    return (void *)(next & ~((uintptr_t)page_size - 1));
}

int64_t mark_slab(void) {
    long size = sysconf(_SC_PAGESIZE);
    if (size <= 0) return 0;
    void *block = vok_block_alloc(MARKER_BYTES);
    if (!block) return 0;
    int64_t marker = (int64_t)(intptr_t)block;
    if ((uintptr_t)marker_page(marker, size) - (uintptr_t)block >= MARKER_BYTES) {
        /* A 64 KiB system page can contain the first block. The next block crosses into the following page. */
        void *next = vok_block_alloc(MARKER_BYTES);
        vok_block_free(block, MARKER_BYTES);
        if (!next) return 0;
        block = next;
        marker = (int64_t)(intptr_t)block;
    }
    volatile unsigned char *page = marker_page(marker, size);
    if ((uintptr_t)page - (uintptr_t)block >= MARKER_BYTES) {
        vok_block_free(block, MARKER_BYTES);
        return 0;
    }
    *page = 1;
    return marker;
}

void free_marker(int64_t marker) { vok_block_free((void *)(intptr_t)marker, MARKER_BYTES); }

int marker_resident(int64_t marker) {
    long size = sysconf(_SC_PAGESIZE);
    unsigned char residency;
    if (!marker || size <= 0 || mincore(marker_page(marker, size), size, &residency)) return -1;
    return residency & 1;
}
