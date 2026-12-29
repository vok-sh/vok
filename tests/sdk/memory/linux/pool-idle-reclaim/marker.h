// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0
#include <stdint.h>

int64_t mark_slab(void);
void free_marker(int64_t marker);
int marker_resident(int64_t marker);
