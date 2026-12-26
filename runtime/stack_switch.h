// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

/* The switch between two stacks on each system: the tasks' (task.c) and the bridge's to CPython (cpython.c). */
#ifndef VOK_STACK_SWITCH_H
#define VOK_STACK_SWITCH_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
static inline size_t vok_stack_page_size(void) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return si.dwPageSize > 4096 ? (size_t)si.dwPageSize : 4096;
}
#else
#include <unistd.h>
#endif

#ifndef VOK_SWITCH_LINKAGE
#define VOK_SWITCH_LINKAGE
#endif

/* vok_switch(&from->sp, to->sp) saves the callee-saved registers on the
 * current stack, stores its pointer and resumes the other stack the same way.
 * A new stack starts in the entry that vok_stack_prepare got. An includer that is a library of its own (cpython.c) names
 * the symbol VOK_SWITCH_SYMBOL, so that it never binds to the runtime's of the program that loads it. */
#ifdef VOK_SWITCH_SYMBOL
#define VOK_SWITCH_NAME_2(s) #s
#define VOK_SWITCH_NAME_1(s) VOK_SWITCH_NAME_2(s)
#define VOK_SWITCH_NAME VOK_SWITCH_NAME_1(VOK_SWITCH_SYMBOL)
#define vok_switch VOK_SWITCH_SYMBOL
#else
#define VOK_SWITCH_NAME "vok_switch"
#endif
void vok_switch(void **from, void *to);
#if defined(__APPLE__)
#define VOK_SWITCH_BEGIN ".text\n.globl _" VOK_SWITCH_NAME "\n_" VOK_SWITCH_NAME ":\n"
#define VOK_SWITCH_END ""
#elif defined(_WIN32)
#define VOK_SWITCH_BEGIN ".text\n.globl " VOK_SWITCH_NAME "\n.def " VOK_SWITCH_NAME "; .scl 2; .type 32; .endef\n" VOK_SWITCH_NAME ":\n"
#define VOK_SWITCH_END ""
#elif defined(__x86_64__)
#define VOK_SWITCH_BEGIN ".text\n.globl " VOK_SWITCH_NAME "\n.type " VOK_SWITCH_NAME ",@function\n" VOK_SWITCH_NAME ":\n"
#define VOK_SWITCH_END ".size " VOK_SWITCH_NAME ", .-" VOK_SWITCH_NAME "\n"
#elif defined(__aarch64__) || defined(__riscv)
#define VOK_SWITCH_BEGIN ".text\n.globl " VOK_SWITCH_NAME "\n.type " VOK_SWITCH_NAME ",%function\n" VOK_SWITCH_NAME ":\n"
#define VOK_SWITCH_END ".size " VOK_SWITCH_NAME ", .-" VOK_SWITCH_NAME "\n"
#endif
#if defined(__x86_64__) && defined(_WIN32)
/* The Windows x64 ABI also keeps rdi, rsi and xmm6-xmm15, takes the arguments in rcx and rdx, and finds the
 * stack through the thread block (gs:0x08 base, gs:0x10 limit), which the system's stack checks read: each
 * stack carries its own bounds. A new frame leaves the 32 bytes the callee may spill its arguments to. The xmm
 * area is unaligned on a new stack (entry must see rsp % 16 == 8), so it moves with movups: movaps faulted there. */
__asm__(VOK_SWITCH_BEGIN
        "  pushq %rbp\n  pushq %rbx\n  pushq %rdi\n  pushq %rsi\n  pushq %r12\n  pushq %r13\n  pushq %r14\n  pushq %r15\n"
        "  pushq %gs:0x10\n  pushq %gs:0x08\n  subq $168, %rsp\n"
        "  movups %xmm6, 0(%rsp)\n  movups %xmm7, 16(%rsp)\n  movups %xmm8, 32(%rsp)\n  movups %xmm9, 48(%rsp)\n  movups %xmm10, 64(%rsp)\n"
        "  movups %xmm11, 80(%rsp)\n  movups %xmm12, 96(%rsp)\n  movups %xmm13, 112(%rsp)\n  movups %xmm14, 128(%rsp)\n  movups %xmm15, 144(%rsp)\n"
        "  stmxcsr 160(%rsp)\n  fnstcw 164(%rsp)\n"
        "  movq %rsp, (%rcx)\n  movq %rdx, %rsp\n"
        "  movups 0(%rsp), %xmm6\n  movups 16(%rsp), %xmm7\n  movups 32(%rsp), %xmm8\n  movups 48(%rsp), %xmm9\n  movups 64(%rsp), %xmm10\n"
        "  movups 80(%rsp), %xmm11\n  movups 96(%rsp), %xmm12\n  movups 112(%rsp), %xmm13\n  movups 128(%rsp), %xmm14\n  movups 144(%rsp), %xmm15\n"
        "  ldmxcsr 160(%rsp)\n  fldcw 164(%rsp)\n  addq $168, %rsp\n"
        "  popq %gs:0x08\n  popq %gs:0x10\n"
        "  popq %r15\n  popq %r14\n  popq %r13\n  popq %r12\n  popq %rsi\n  popq %rdi\n  popq %rbx\n  popq %rbp\n  ret\n"
        VOK_SWITCH_END);
/* 21 words of xmm and control state, the stack base and limit, eight registers and the return address. */
enum { FRAME_WORDS = 32 };
VOK_SWITCH_LINKAGE void vok_stack_prepare(void **sp, void *stack, size_t size, void (*entry)(void)) {
    void *top = (char *)stack + size;
    uint64_t *frame = (uint64_t *)top - FRAME_WORDS - 5;  /* entry sees rsp % 16 == 8 and 32 bytes above its return address */
    memset(frame, 0, FRAME_WORDS * sizeof(uint64_t));
    frame[20] = 0x1F80u | ((uint64_t)0x037Fu << 32);      /* default mxcsr, x87 control */
    frame[21] = (uint64_t)(uintptr_t)top;                  /* stack base */
    frame[22] = (uint64_t)(uintptr_t)((char *)stack + vok_stack_page_size()); /* stack limit: above the guard page */
    frame[31] = (uint64_t)(uintptr_t)entry;
    *sp = frame;
}
#elif defined(__x86_64__)
__asm__(VOK_SWITCH_BEGIN
        "  pushq %rbp\n  pushq %rbx\n  pushq %r12\n  pushq %r13\n  pushq %r14\n  pushq %r15\n"
        "  subq $8, %rsp\n  stmxcsr (%rsp)\n  fnstcw 4(%rsp)\n"
        "  movq %rsp, (%rdi)\n  movq %rsi, %rsp\n"
        "  ldmxcsr (%rsp)\n  fldcw 4(%rsp)\n  addq $8, %rsp\n"
        "  popq %r15\n  popq %r14\n  popq %r13\n  popq %r12\n  popq %rbx\n  popq %rbp\n  ret\n"
        VOK_SWITCH_END);
enum { FRAME_WORDS = 8 };
VOK_SWITCH_LINKAGE void vok_stack_prepare(void **sp, void *stack, size_t size, void (*entry)(void)) {
    void *top = (char *)stack + size;
    uint64_t *frame = (uint64_t *)top - FRAME_WORDS - 1;  /* entry sees rsp % 16 == 8 */
    memset(frame, 0, (FRAME_WORDS + 1) * sizeof(uint64_t));
    frame[0] = 0x1F80u | ((uint64_t)0x037Fu << 32);       /* default mxcsr, x87 control */
    frame[7] = (uint64_t)(uintptr_t)entry;
    *sp = frame;
}
#elif defined(__aarch64__)
__asm__(VOK_SWITCH_BEGIN
        "  sub sp, sp, #176\n"
        "  stp x19, x20, [sp, #0]\n  stp x21, x22, [sp, #16]\n  stp x23, x24, [sp, #32]\n"
        "  stp x25, x26, [sp, #48]\n  stp x27, x28, [sp, #64]\n  stp x29, x30, [sp, #80]\n"
        "  stp d8, d9, [sp, #96]\n  stp d10, d11, [sp, #112]\n  stp d12, d13, [sp, #128]\n  stp d14, d15, [sp, #144]\n"
        "  mov x2, sp\n  str x2, [x0]\n  mov sp, x1\n"
        "  ldp x19, x20, [sp, #0]\n  ldp x21, x22, [sp, #16]\n  ldp x23, x24, [sp, #32]\n"
        "  ldp x25, x26, [sp, #48]\n  ldp x27, x28, [sp, #64]\n  ldp x29, x30, [sp, #80]\n"
        "  ldp d8, d9, [sp, #96]\n  ldp d10, d11, [sp, #112]\n  ldp d12, d13, [sp, #128]\n  ldp d14, d15, [sp, #144]\n"
        "  add sp, sp, #176\n  ret\n"
        VOK_SWITCH_END);
VOK_SWITCH_LINKAGE void vok_stack_prepare(void **sp, void *stack, size_t size, void (*entry)(void)) {
    void *top = (char *)stack + size;
    uint64_t *frame = (uint64_t *)top - 22;
    memset(frame, 0, 22 * sizeof(uint64_t));
    frame[11] = (uint64_t)(uintptr_t)entry;  /* x30 */
    *sp = frame;
}
#elif defined(__riscv) && __SIZEOF_POINTER__ == 8 && defined(__riscv_float_abi_double)
/* RV64 with the D extension (lp64d): ra, s0-s11 and fs0-fs11, 25 words in a 208-byte frame that keeps sp 16-aligned. */
__asm__(VOK_SWITCH_BEGIN
        "  addi sp, sp, -208\n"
        "  sd ra, 0(sp)\n  sd s0, 8(sp)\n  sd s1, 16(sp)\n  sd s2, 24(sp)\n  sd s3, 32(sp)\n  sd s4, 40(sp)\n  sd s5, 48(sp)\n"
        "  sd s6, 56(sp)\n  sd s7, 64(sp)\n  sd s8, 72(sp)\n  sd s9, 80(sp)\n  sd s10, 88(sp)\n  sd s11, 96(sp)\n"
        "  fsd fs0, 104(sp)\n  fsd fs1, 112(sp)\n  fsd fs2, 120(sp)\n  fsd fs3, 128(sp)\n  fsd fs4, 136(sp)\n  fsd fs5, 144(sp)\n"
        "  fsd fs6, 152(sp)\n  fsd fs7, 160(sp)\n  fsd fs8, 168(sp)\n  fsd fs9, 176(sp)\n  fsd fs10, 184(sp)\n  fsd fs11, 192(sp)\n"
        "  sd sp, 0(a0)\n  mv sp, a1\n"
        "  ld ra, 0(sp)\n  ld s0, 8(sp)\n  ld s1, 16(sp)\n  ld s2, 24(sp)\n  ld s3, 32(sp)\n  ld s4, 40(sp)\n  ld s5, 48(sp)\n"
        "  ld s6, 56(sp)\n  ld s7, 64(sp)\n  ld s8, 72(sp)\n  ld s9, 80(sp)\n  ld s10, 88(sp)\n  ld s11, 96(sp)\n"
        "  fld fs0, 104(sp)\n  fld fs1, 112(sp)\n  fld fs2, 120(sp)\n  fld fs3, 128(sp)\n  fld fs4, 136(sp)\n  fld fs5, 144(sp)\n"
        "  fld fs6, 152(sp)\n  fld fs7, 160(sp)\n  fld fs8, 168(sp)\n  fld fs9, 176(sp)\n  fld fs10, 184(sp)\n  fld fs11, 192(sp)\n"
        "  addi sp, sp, 208\n  ret\n"
        VOK_SWITCH_END);
VOK_SWITCH_LINKAGE void vok_stack_prepare(void **sp, void *stack, size_t size, void (*entry)(void)) {
    void *top = (char *)stack + size;
    uint64_t *frame = (uint64_t *)top - 26;
    memset(frame, 0, 26 * sizeof(uint64_t));
    frame[0] = (uint64_t)(uintptr_t)entry;  /* ra */
    *sp = frame;
}
#else
#error "Vok tasks need an x86-64, AArch64 or RV64GC stack switch"
#endif

#endif
