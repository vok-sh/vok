// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

/* Shared coroutine stack management for
 * native language bridges (runtime/cpython.c and runtime/napi.c). */
#ifndef VOK_COROUTINE_H
#define VOK_COROUTINE_H

#include <stddef.h>

enum { STACK_BYTES = 8 << 20 };

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

static inline size_t coroutine_guard_bytes(void) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return si.dwPageSize > 4096 ? (size_t)si.dwPageSize : 4096;
}

static inline void *coroutine_stack_alloc(void (*on_exhausted)(void)) {
    void *stack = VirtualAlloc(NULL, STACK_BYTES, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!stack) on_exhausted();
    /* With no guard a deep call would write below the stack. */
    DWORD old_prot = 0;
    if (!VirtualProtect(stack, coroutine_guard_bytes(), PAGE_NOACCESS, &old_prot)) on_exhausted();
    return stack;
}
#else
#include <sys/mman.h>
#include <unistd.h>

static inline size_t coroutine_guard_bytes(void) {
    long ps = sysconf(_SC_PAGESIZE);
    return ps > 4096 ? (size_t)ps : 4096;
}

static inline void *coroutine_stack_alloc(void (*on_exhausted)(void)) {
    void *stack = mmap(NULL, STACK_BYTES, PROT_READ | PROT_WRITE,
                       MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (stack == MAP_FAILED) on_exhausted();
    /* With no guard a deep call would write below the stack. */
    if (mprotect(stack, coroutine_guard_bytes(), PROT_NONE)) on_exhausted();
    return stack;
}
#endif

#endif
