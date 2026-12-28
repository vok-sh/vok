// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

/* Structured tasks (task.h): stackful coroutines switched by a few lines of
 * assembly, one ready queue, and the services I/O loop when nothing is ready. */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "task.h"
#include "runtime.h"
#include "process.h"
#include "replay.h"
#include "value_layout.h"
#include "profile.h"
#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include "win32.h"
#else
#include <sys/mman.h>
#endif
#include <time.h>
#include <unistd.h>
#ifdef __linux__
#include <sys/syscall.h>
#endif

/* The reasons of R014 that many calls share (vok_fault_because): the fault's name alone has many causes. */
#define NO_TASKS "tasks do not run in this context (it has no scheduler)"
#define BAD_SPAN "a Vok span has a negative length or no address"
#define NO_CHANNEL "the channel or cell is not there: it was closed, or the task that made it ended (Task.lasting keeps one for its thread)"
#define NO_TIMER "a timer could not start"
static int32_t refuse(const char *why) { return vok_fault_because(VOK_FAULT_TASK, why); }
/* A value refused at a thread's edge (vok_value_transfer gave the reference and the path to it): WHOSE it is, and
 * SITE, where its closure is (`NAME (FILE:LINE)`), when there is one. */
static int32_t unsent(const char *whose, const char *site) {
    vok_fault_adding(" of "); vok_fault_adding(whose);
    if (site) { vok_fault_adding(" "); vok_fault_adding(site); }
    vok_fault_adding(". Fields, cases and elements count from 0.");
    return VOK_FAULT_TASK;
}
VOK_TLS void *vok_live_generation;
void **vok_live_slot(void) { return &vok_live_generation; }
static _Atomic(void *) live_publication;
void *vok_live_snapshot(void) {
    return atomic_load_explicit(&live_publication,memory_order_acquire);
}
/* Who holds a publication (runtime/live.vok frees one only when nobody does, vok_live_held). Every publication
 * begins with this count: the holders outside a running activation (a task's, thread's or parallel section's pin, and
 * the table a parked task resumes with). A running activation's table is its thread's vok_live_generation, which
 * vok_live_held reads directly; the frames below it hold only that table or their task's pin. */
typedef struct { _Atomic int64_t holds; } LiveHolds;   /* the count in the low 32 bits, the releases so far above them */
#define LIVE_RELEASED ((INT64_C(1) << 32) - 1)
static LiveHolds *live_holds(void *publication) { return (LiveHolds *)((uintptr_t)publication & ~(uintptr_t)1); }
static void live_hold(void *publication) {
    if (publication) atomic_fetch_add_explicit(&live_holds(publication)->holds, 1, memory_order_seq_cst);
}
/* Release a pin of vok_live_pin, or the hold of a parked task. */
void vok_live_unpin(void *publication) {
    if (publication) atomic_fetch_add_explicit(&live_holds(publication)->holds, LIVE_RELEASED, memory_order_seq_cst);
}
static void live_set(void *publication) { __atomic_store_n(&vok_live_generation, publication, __ATOMIC_RELEASE); }
/* The threads whose vok_live_generation took a table from the newest publication (vok_live_acquire). A
 * thread whose registration failed makes every table uncertain, so none is freed. */
static pthread_mutex_t live_threads_lock = PTHREAD_MUTEX_INITIALIZER;
static void ***live_threads; static size_t live_thread_count, live_thread_capacity;
static int live_untracked;
static pthread_key_t live_thread_key; static pthread_once_t live_thread_once = PTHREAD_ONCE_INIT;
static VOK_TLS int live_registered;
static void task_fork_ensure(void);
static void live_unregister(void *slot) {
    pthread_mutex_lock(&live_threads_lock);
    for (size_t i = 0; i < live_thread_count; i++)
        if (live_threads[i] == slot) { live_threads[i] = live_threads[--live_thread_count]; break; }
    pthread_mutex_unlock(&live_threads_lock);
}
static void live_thread_key_create(void) { if (pthread_key_create(&live_thread_key, live_unregister)) live_untracked = 1; }
static void live_register(void) {
    task_fork_ensure();
    live_registered = 1;
    pthread_once(&live_thread_once, live_thread_key_create);
    pthread_mutex_lock(&live_threads_lock);
    if (live_thread_count == live_thread_capacity) {
        size_t capacity = live_thread_capacity ? live_thread_capacity * 2 : 16;
        void ***grown = realloc(live_threads, capacity * sizeof(*grown));
        if (grown) { live_threads = grown; live_thread_capacity = capacity; }
    }
    if (live_untracked || live_thread_count == live_thread_capacity || pthread_setspecific(live_thread_key, &vok_live_generation))
        live_untracked = 1;
    else live_threads[live_thread_count++] = &vok_live_generation;
    pthread_mutex_unlock(&live_threads_lock);
}
/* The newest publication, made this thread's vok_live_generation (a hazard pointer): it is stored, then checked
 * to be still the newest, so a freeing host that replaced it first (vok_live_held) always sees the store. */
void *vok_live_acquire(void) {
    if (!live_registered) live_register();
    void *newest;
    do {
        newest = vok_live_snapshot();
        __atomic_exchange_n(&vok_live_generation, newest, __ATOMIC_SEQ_CST);
    } while (newest != vok_live_snapshot());
    return newest;
}
/* Whether PUBLICATION, no longer the newest, may still run. A hold moves from the count to a thread's table by a store
 * before the release, and back by an increment before the store, so a hold that the threads did not show is in the
 * count, unless it was released between the two reads: then the count of releases changed, and both are read again. */
int vok_live_held(void *publication) {
    atomic_thread_fence(memory_order_seq_cst);
    for (;;) {
        int64_t before = atomic_load_explicit(&live_holds(publication)->holds, memory_order_seq_cst);
        pthread_mutex_lock(&live_threads_lock);
        int held = live_untracked;
        for (size_t i = 0; i < live_thread_count && !held; i++)
            held = live_holds(__atomic_load_n(live_threads[i], __ATOMIC_SEQ_CST)) == publication;
        pthread_mutex_unlock(&live_threads_lock);
        int64_t after = atomic_load_explicit(&live_holds(publication)->holds, memory_order_seq_cst);
        if (held || (uint32_t)after) return 1;
        if (before >> 32 == after >> 32) return 0;
    }
}
/* The table a task, thread or parallel frame starts with, held until vok_live_unpin. Inside a live call it is that
 * call's table. The work of the call itself (KEEP: an async call's task, a parallel frame) keeps it untagged, so it runs
 * that code until it ends. A spawned task or thread is work of its own: its pin is tagged in bit 0 as unscoped, as one
 * made outside a call is the newest publication tagged. Dispatched calls keep an unscoped pin, so the work sees one
 * table across its suspensions, but a request boundary (vok_live_scope) replaces it with the newest. A server's
 * workers then serve each request on the current table wherever they started; untagged, they served the first
 * publication forever (GZS-2, 2026-10-13, spawned at startup; a deploy, 2026-11-26, spawned in a call of main). */
void *vok_live_pin(int keep) {
    void *pinned = vok_live_generation;
    if (pinned) { live_hold(pinned); return keep ? pinned : (void *)((uintptr_t)pinned | 1u); }
    if (!vok_live_snapshot()) return NULL;
    void *newest = vok_live_acquire();
    live_hold(newest);
    live_set(NULL);
    return newest ? (void *)((uintptr_t)newest | 1u) : NULL;
}
void vok_live_publish(void *publication) {
    atomic_store_explicit(&live_publication,publication,memory_order_release);
}
int vok_live_replace(void *expected,void *publication) {
    return atomic_compare_exchange_strong_explicit(&live_publication,&expected,publication,memory_order_acq_rel,memory_order_acquire);
}

enum {
    TASK_STACK_MIN_BYTES = 65536, TASK_STACK_DEFAULT_BYTES = 8 << 20, TASK_STACK_MOST_BYTES = 1 << 30,
    TASK_SPARE_INITIAL_CAPACITY = 16, TASK_SPARE_IDLE_MS = 1000, TASK_TABLE_INITIAL_CAPACITY = 64,
    CHANNEL_TABLE_INITIAL_CAPACITY = 16, CHANNEL_MAX_CAPACITY = 1 << 24
};

#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#define VOK_ASAN 1
#endif
#endif
#if defined(__SANITIZE_ADDRESS__)
#define VOK_ASAN 1
#endif
#ifdef VOK_ASAN
void __sanitizer_start_switch_fiber(void **fake_stack_save, const void *bottom, size_t size);
void __sanitizer_finish_switch_fiber(void *fake_stack_save, const void **bottom_old, size_t *size_old);
#endif

void vok_task_entry(void);
#include "stack_switch.h"
/* A new stack that starts in ENTRY: a task's. */
static void prepare_stack(void **sp, void *stack, size_t size) { vok_stack_prepare(sp, stack, size, vok_task_entry); }

/* TASK_HELD: it waits for vok_task_resolve, and nothing else counts on it: no deadlock, and a program that ends does not wait for it. */
typedef enum { TASK_READY, TASK_RUNNING, TASK_PARKED, TASK_HELD, TASK_DONE } TaskState;
struct Vok_Task {
    int64_t id;
    Vok_Scheduler *scheduler;
    Vok_Task *parent, *children, *sibling, *previous_sibling;  /* records this task owns */
    int64_t slot;  /* its place in the scheduler's table */
    Vok_Task *next_ready, *waiters, *next_waiter;
    TaskState state;
    int shield;          /* Task.shield: while above 0, a cancel waits; the first wait after the last unshield faults (12). */
    int joiners;  /* tasks parked in await_done on it: a retired record waits for them */
    int32_t fault;
    int32_t gathering;   /* Promise.all's own task: those left */
    uint8_t started, cancelled, finishing, deadlocked, taken;  /* bytes, together: a larger record slows a program of many tasks */
    uint8_t unjoined;        /* nothing can join it (vok_task_unjoined): it retires itself at its end */
    uint8_t cell_cancelled;  /* Cell.wait has returned -1 for this task: its next wait must end it. */
    uint8_t program;         /* the program's, not its parent's: an async call of a .ts file, the Promise of an executor, the timers' task */
    uint8_t handed;          /* its parent ended, and the root has it (hand_over) */
    uint8_t rejected;        /* it ended with a rejection, a value for its joiner (vok_task_unheard) */
    uint8_t heard;           /* somebody saw to its rejection (Promise.all, whose other Promise failed first) */
    uint8_t unheard;         /* in scheduler->unheard: it failed and nobody waits for it; UNHEARD_LOST once nobody did; next_waiter links it there */
    uint8_t shared;          /* owned by a Task.shared Promise: settled into _kept before retirement; unread handed-over ones are bounded by KEPT_ENDED */
    uint8_t reported;        /* its fault report was already printed by lose(): forget() must not print it again */
    uint8_t replay_woken;  /* a replayed batch woke it (replay.h): its sleep's timer fired */
    uint8_t live_parked, live_noted;  /* its table is held (live_generation) */
    int64_t gathered_by; /* the task whose Promise.all holds it, 0 for none */
    int64_t gathered_first;  /* Promise.all's own task: the first that failed */
    char *report;  /* its fault's report (vok_fault_text) until a join takes it */
    int64_t module_making;  /* module initializers it runs now: what they make is the root's (vok_module_making) */
    const char *site;  /* where its closure is, `NAME (FILE:LINE)` (compiler/llvm.vok spawnSite); NULL for main's root */
    const char *waits;  /* what it is parked in, when the park says (a path call); vok_task_holder reads it */
    void *sp, *stack; size_t stack_size;
    Vok_TaskRun run; Vok_TaskDrop drop; void *box; uint64_t box_size;
    const char *key; int64_t key_length;
    int64_t stack_floor;
    /* The table it resumes with (held while it is parked: live_parked), and its pin (live_base) until it ends. */
    void *live_generation, *live_base;
    Vok_HeapStack roots;
    /* The box's closure (until it has run) and result (until taken), when they hold Refs. */
    const Vok_ValueLayout *result_layout, *closure_layout; uint64_t closure_offset;
    Vok_HeapHold result_hold, closure_hold;
    Vok_TaskDefer *deferred;
    Vok_MemoryScope *memory_scope;  /* its innermost budget scope while it is parked */
    int64_t deadline_ms;  /* cooperative CPU deadline (coarse ms), 0 for none */
    int64_t deadlines;    /* the Task.bounded calls it is in */
    int64_t fuel_remaining; /* deterministic cooperative loop fuel (context word 72), 0 for unlimited */
    uint64_t profile_id, profile_span;  /* its id and running span in the profile (profile.h), given when it first runs */
#ifdef VOK_ASAN
    void *fake_stack;
#endif
};
struct Vok_Scheduler {
    Vok_Services *services;
    Vok_WorldServices *world;
    Vok_Heap *heap;
    Vok_Context *context;
    Vok_Task root, *current, *ready, *ready_tail, *zombie;
    size_t stack_size;  /* of each task's stack (stack_bytes), from the first one on */
    /* Task ids: slot + 1, plus the slot's generation << 32, so a slot freed
     * and reused never answers for an id that ended (lookup). Records leave
     * when joined to a fault or taken (retire), not only when their parent
     * ends: a long-running parent (a server loop) holds only live children. */
    Vok_Task **table; int64_t capacity, next_id;
    int64_t yields;  /* yields so far: where a recorded batch was delivered (replay.h) */
    int64_t turns;  /* how many times a task left the CPU (vok_task_turn) */
    Vok_Task *before_tail;  /* the task ahead of the ready queue's last one, as of its enqueue (vok_task_start) */
    Vok_Task *unheard, *unheard_tail;  /* those that failed with nobody waiting, in their order: lost once no task is ready (lose) */
    Vok_Task *idler; int64_t idler_since; int idler_last;  /* the task that waits until no other is ready (vok_task_idle) */
    int64_t *kept; int64_t kept_at;  /* ended tasks of the program that a later await may still take (keep_ended) */
    char *lost;  /* the report of a failure that nobody took, for main */
    int serving, exits, settling;  /* it goes on after a lost failure; a lost failure ends the process; main has returned */
    Vok_TaskDefer *root_mark;  /* the outermost Task.contained mark in the root task's list, NULL when none runs there */
    int32_t contained;  /* the fault the last Task.contained held (vok_task_contained_fault), 0 when it returned */
    /* When the running task got the thread, in coarse ms (held), and its id; the watchdog thread reads both. */
    _Atomic int64_t slice_at, running, deadline_ms;
    _Atomic(const char *) running_site;  /* the running task's site, for the watchdog */
    _Atomic int64_t alive;  /* spawned tasks not done: with none, the root delays no other task */
    /* Tasks parked in a join of another task. Such a task waits for that task alone, so the running task delays it only
     * through the task it joins: a World whose other tasks all join (a worker thread that runs each job in a task and
     * joins it) has no task that waits for the thread. */
    _Atomic int64_t joining;
    Vok_Scheduler *watch_next; int64_t watch_warned, watch_ended; int watching;
    /* The thread, and what the watchdog saw it blocked in or running during the slice (under watch_lock). */
    int tid; int64_t blocked_at; char blocked[160];
    _Atomic(const char *) phase; int64_t phase_at; const char *phase_seen;
    int64_t cpu_waited;  /* cpu_wait_ns of the thread at the last long slice (held) */
    int64_t cpu_at_ms, cpu_ns; /* the thread's CPU time, read at the first slice of the millisecond cpu_at_ms (begin_slice) */
    uint32_t *generations; int64_t *free_slots, free_count, free_capacity;
    Vok_Task *retired;  /* records to free at the next task call (their result was just moved out) */
    struct Thread *retired_threads;  /* joined thread boxes wait until their result has been moved out, too */
    char *joined;  /* the report of the fault the last join returned, until Task.join takes it (vok_task_fault_report) */
    /* Stacks of finished tasks kept for the next spawns (guard page
     * included): a spawn then costs no mmap, guard or page faults (12 µs a
     * query in VokDB, b497234), and an exit no munmap (4.4 µs a task at
     * 100,000, bench/runtime/tasks). Past the first 16 their pages are given back
     * with MADV_DONTNEED, so the list holds address space, not memory. MADV_FREE left them in the RSS and the cgroup
     * until the host ran short: a server held 120 MB after a burst of 10,000 connections. */
    void **spare; size_t spare_size; int64_t spares, spare_capacity, cold;
    /* The fewest warm spares (spares - cold) since idle_at: that many lay unused all that time (trim_spares). */
    int64_t idle_low, idle_at;
    /* New stacks are cut from runs of neighbours (stack_cut): arena is the next one, arena_left how many are left. */
    char *arena; size_t arena_size; int64_t arena_left, arena_run;
#ifdef VOK_ASAN
    /* The OS thread's stack bounds, captured on the first switch off root so switching back never passes (NULL, 0). */
    const void *root_stack; size_t root_stack_size;
    Vok_Task *switched_from;
#endif
};

/* The scheduler a new stack finds in vok_task_entry. */
static VOK_TLS Vok_Scheduler *starting;
/* This thread's scheduler, for a runtime call that has no context (vok_task_blocking). */
static VOK_TLS Vok_Scheduler *here;
static Vok_Scheduler *of(Vok_Context *context) {
    return context ? (Vok_Scheduler *)(uintptr_t)context->reserved3 : NULL;
}
/* MADV_GUARD_INSTALL (linux/mman.h, Linux 6.13), which older headers lack. */
#if defined(__linux__)
#define VOK_MADV_GUARD_INSTALL 102
#define VOK_STACK_FLAGS (MAP_NORESERVE | MAP_STACK)
#else
#define VOK_STACK_FLAGS 0
#endif
static size_t stack_bytes(void) {
    const char *text = vok_inputs_getenv("VOK_TASK_STACK");
    long long value = text ? strtoll(text, NULL, 10) : 0;
    if (value < TASK_STACK_MIN_BYTES) return (size_t)TASK_STACK_DEFAULT_BYTES;
    /* Whole pages of every page size (64 KiB is the largest), or the guard below the stack could not be set. */
    if (value > TASK_STACK_MOST_BYTES) value = TASK_STACK_MOST_BYTES;
    return ((size_t)value + 65535) & ~(size_t)65535;
}

/* vok_module_hook: the running task counts the module initializers it runs (vok_task_defer). */
static void module_step(Vok_Context *context, int64_t step) {
    Vok_Task *task = vok_task_current(context);
    if (task) task->module_making += step;
}
static pthread_once_t module_hook_once = PTHREAD_ONCE_INIT;
static void module_hook_init(void) { vok_module_hook = module_step; }
Vok_Scheduler *vok_scheduler_create(Vok_Services *services, Vok_WorldServices *world) {
    pthread_once(&module_hook_once, module_hook_init);
    Vok_Scheduler *scheduler = calloc(1, sizeof(*scheduler));
    if (!scheduler) return NULL;
    scheduler->services = services; scheduler->world = world;
    scheduler->heap = vok_world_services_heap(world);
    scheduler->root.scheduler = scheduler; scheduler->root.state = TASK_RUNNING; scheduler->root.started = 1;
    scheduler->current = &scheduler->root; scheduler->next_id = 1; atomic_store_explicit(&scheduler->slice_at, vok_clock_ms(), memory_order_relaxed);
    return scheduler;
}

void vok_scheduler_bind(Vok_Scheduler *scheduler, Vok_Context *context) {
    scheduler->context = context; context->reserved3 = (int64_t)(uintptr_t)scheduler; here = scheduler;
}
static void enqueue(Vok_Task *task) {
    Vok_Scheduler *scheduler = task->scheduler;
    task->state = TASK_READY; task->next_ready = NULL; scheduler->before_tail = scheduler->ready_tail;
    if (scheduler->ready_tail) scheduler->ready_tail->next_ready = task; else scheduler->ready = task;
    scheduler->ready_tail = task;
}
/* The task is the next to run: at the head of the ready queue, ahead of the others. */
/* TASK, which has ended, takes a place in the ready queue: its turn is the reaction of the Promise.all that holds it (reacts). */
static void react(Vok_Scheduler *scheduler, Vok_Task *task) {
    task->joiners++; task->next_ready = NULL; scheduler->before_tail = scheduler->ready_tail;
    if (scheduler->ready_tail) scheduler->ready_tail->next_ready = task; else scheduler->ready = task;
    scheduler->ready_tail = task;
}
static void enqueue_first(Vok_Task *task) {
    Vok_Scheduler *scheduler = task->scheduler;
    task->state = TASK_READY; task->next_ready = scheduler->ready; scheduler->ready = task;
    if (!scheduler->ready_tail) scheduler->ready_tail = task;
}
/* A task handed a channel value runs next, so the value (a pooled connection) does not idle behind the ready queue. */
static uint64_t profile_of(Vok_Task *task);
static void enqueue_next(Vok_Task *task) {
    if (task->state != TASK_PARKED) return;
    if (vok_profile_on) vok_profile_wake(profile_of(task));
    vok_replay_woke(task->id);
    enqueue_first(task);
}
int vok_task_others(Vok_Context *context) { Vok_Scheduler *scheduler = (Vok_Scheduler *)(uintptr_t)context->reserved3; return scheduler && scheduler->ready; }
static Vok_Task *dequeue(Vok_Scheduler *scheduler) {
    Vok_Task *task = scheduler->ready;
    if (task) { scheduler->ready = task->next_ready; if (!scheduler->ready) scheduler->ready_tail = NULL; task->next_ready = NULL; }
    return task;
}
/* The spares are a stack: the top ones are warm, spare[0..cold) were given back to the kernel. A spare unused for
 * TASK_SPARE_IDLE_MS goes back, as the allocator's empty pages do (memory.vok IDLE_MS): those below the fewest warm
 * spares of the window lay unused all of it. A fixed count of warm spares instead gave back and faulted in a stack per
 * request once a server ran more tasks at once than the count (one 8 MiB madvise a request, 2026-11-08). Called when a
 * stack is released and before the scheduler waits, so a burst's stacks go back within two windows. */
static void trim_spares(Vok_Scheduler *scheduler, int64_t now) {
    if (now - scheduler->idle_at < TASK_SPARE_IDLE_MS) return;
    for (int64_t n = scheduler->idle_low; n > 0 && scheduler->cold < scheduler->spares; n--) {
        if (madvise(scheduler->spare[scheduler->cold], scheduler->spare_size, MADV_DONTNEED) != 0) {
            munmap(scheduler->spare[scheduler->cold], scheduler->spare_size);
            scheduler->spare[scheduler->cold] = scheduler->spare[--scheduler->spares];
        } else scheduler->cold++;
    }
    scheduler->idle_low = scheduler->spares - scheduler->cold; scheduler->idle_at = now;
}
static void release_stack(Vok_Task *task) {
    if (!task->stack) return;
    Vok_Scheduler *scheduler = task->scheduler;
    if (scheduler->spares == scheduler->spare_capacity) {
        int64_t capacity = scheduler->spare_capacity ? scheduler->spare_capacity * 2 : TASK_SPARE_INITIAL_CAPACITY;
        void **grown = realloc(scheduler->spare, (size_t)capacity * sizeof(void *));
        if (grown) { scheduler->spare = grown; scheduler->spare_capacity = capacity; }
    }
    if (scheduler->spares < scheduler->spare_capacity) {
        scheduler->spare[scheduler->spares++] = task->stack; scheduler->spare_size = task->stack_size;
    } else munmap(task->stack, task->stack_size);
    trim_spares(scheduler, vok_clock_ms());
    task->stack = NULL;
}
/* A new stack of SIZE bytes. A task touches its stack's top page and its guard page, and Linux holds one 4 KiB page
 * table for each 2 MiB of addresses in use. Separate mappings of 8 MiB lay apart (the kernel aligns them for huge
 * pages), so each task took two tables: 8 KiB, more than its 4.6 KiB of pages (bench/runtime/tasks). So on Linux a
 * stack is cut from a run of neighbours that starts 1 MiB into a 2 MiB window: a stack's top page and the next one's
 * guard share a table, one a task. Runs grow from 4 stacks to 64; freeing one stack unmaps only its part. Elsewhere
 * each stack is its own mapping: Windows' munmap releases a whole allocation. */
void vok_profile_name(const void *at, uint64_t size, const char *name);
static void *stack_cut(Vok_Scheduler *scheduler, size_t size) {
#if defined(__linux__)
    enum { WINDOW = 2u << 20 };
    if (!scheduler->arena_left || scheduler->arena_size != size) {
        if (scheduler->arena_left) munmap(scheduler->arena, (size_t)scheduler->arena_left * scheduler->arena_size);
        scheduler->arena_left = 0;
        int64_t count = scheduler->arena_run ? scheduler->arena_run * 2 : 4;
        if (count > 64) count = 64;
        size_t bytes = (size_t)count * size, slack = size % WINDOW ? 0 : WINDOW;
        char *raw = mmap(NULL, bytes + slack, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | VOK_STACK_FLAGS, -1, 0);
        if (raw == MAP_FAILED) return MAP_FAILED;
        char *start = raw;
        if (slack) {
            start = (char *)(((uintptr_t)raw + WINDOW / 2 + WINDOW - 1) / WINDOW * WINDOW - WINDOW / 2);
            if (start > raw) munmap(raw, (size_t)(start - raw));
            if (raw + slack > start) munmap(start + bytes, (size_t)(raw + slack - start));
        }
        /* A huge page under a stack's top would cost 2 MiB a task where MAP_STACK does not already refuse them. */
        madvise(start, bytes, MADV_NOHUGEPAGE);
        vok_profile_name(start, bytes, "task stacks");
        scheduler->arena = start; scheduler->arena_size = size; scheduler->arena_left = count; scheduler->arena_run = count;
    }
    char *stack = scheduler->arena; scheduler->arena += size; scheduler->arena_left--;
    return stack;
#else
    (void)scheduler;
    return mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | VOK_STACK_FLAGS, -1, 0);
#endif
}
static void reap(Vok_Scheduler *scheduler) {
    if (scheduler->zombie && scheduler->zombie != scheduler->current) { release_stack(scheduler->zombie); scheduler->zombie = NULL; }
}
/* The running task may take TICKS more loop ticks, 0 for no limit. A loop reads the grant bit, and the count only with it. */
static void set_fuel(Vok_Context *context, int64_t ticks) {
    _Atomic int64_t *grants = (_Atomic int64_t *)&context->grants;
    context->fuel_remaining = ticks;
    if (ticks) atomic_fetch_or_explicit(grants, VOK_GRANT_FUEL, memory_order_relaxed);
    else if (atomic_load_explicit(grants, memory_order_relaxed) & VOK_GRANT_FUEL)
        atomic_fetch_and_explicit(grants, ~((int64_t)VOK_GRANT_FUEL), memory_order_relaxed);
}
#ifdef VOK_ASAN
static void asan_finish_switch(Vok_Scheduler *scheduler, void *fake_stack) {
    const void *old_bottom = NULL;
    size_t old_size = 0;
    __sanitizer_finish_switch_fiber(fake_stack, &old_bottom, &old_size);
    if (scheduler->switched_from == &scheduler->root && !scheduler->root_stack) {
        scheduler->root_stack = old_bottom;
        scheduler->root_stack_size = old_size;
    }
}
#endif
/* Leave the current task for `next`; returns when the current task resumes. */
static void switch_to(Vok_Scheduler *scheduler, Vok_Task *next) {
    Vok_Task *previous = scheduler->current;
    previous->stack_floor = scheduler->context->stack_floor;
    previous->live_generation = vok_live_generation;
    /* Its table is held while it is parked: the hold comes before the thread's table changes (vok_live_held). */
    if (previous->live_generation && previous->state != TASK_DONE) { live_hold(previous->live_generation); previous->live_parked = 1; }
    /* A finished task has unwound all its frames: nothing to park. */
    if (scheduler->heap && previous->state != TASK_DONE) vok_heap_park_roots(scheduler->heap, &previous->roots);
    /* A budget scope bounds its own task only: the next one runs on the World's budget, or its own scope. */
    vok_memory_scope_park((int64_t *)scheduler->context); previous->memory_scope = vok_memory_scope;
    vok_memory_scope = next->memory_scope; next->memory_scope = NULL; vok_memory_scope_resume((int64_t *)scheduler->context);
    /* Deterministic loop fuel follows the task (context word 72). */
    previous->fuel_remaining = scheduler->context->fuel_remaining;
    set_fuel(scheduler->context, next->fuel_remaining);
    /* The limit follows the task: what ended for one task (its deadline, or a held thread) does not end the next. */
    atomic_store_explicit(&scheduler->deadline_ms, 0, memory_order_release);
    if (next->deadline_ms > 0 && vok_clock_ms() >= next->deadline_ms) {
        atomic_fetch_or_explicit((_Atomic int64_t *)&scheduler->context->grants, VOK_GRANT_TIMEOUT, memory_order_relaxed);
    } else {
        atomic_fetch_and_explicit((_Atomic int64_t *)&scheduler->context->grants, ~((int64_t)VOK_GRANT_TIMEOUT), memory_order_relaxed);
    }
    atomic_store_explicit(&scheduler->deadline_ms, next->deadline_ms, memory_order_release);
    scheduler->current = next; next->state = TASK_RUNNING; scheduler->context->stack_floor = next->stack_floor;
    live_set(next->live_generation);
    if (next->live_parked) { next->live_parked = 0; vok_live_unpin(next->live_generation); }
    if (scheduler->heap) vok_heap_resume_roots(scheduler->heap, &next->roots);
#ifdef VOK_ASAN
    void **fake = previous->state == TASK_DONE ? NULL : &previous->fake_stack;
    const void *next_bottom = next->stack ? next->stack : scheduler->root_stack;
    size_t next_size = next->stack ? next->stack_size : scheduler->root_stack_size;
    scheduler->switched_from = previous;
    __sanitizer_start_switch_fiber(fake, next_bottom, next_size);
#endif
    starting = scheduler;
    vok_switch(&previous->sp, next->sp);
#ifdef VOK_ASAN
    asan_finish_switch(scheduler, previous->fake_stack);
    previous->fake_stack = NULL;
#endif
    reap(scheduler);
}
/* The current task has stopped running (parked, yielded or done): run others
 * and the I/O loop until it is resumed. A parked task that nothing can wake
 * any more is resumed as deadlocked. */
/* Tasks are cooperative: nothing preempts one, so a task that runs this long without a suspension point while other
 * work waits has delayed all of it (docs/internals/runtime.md, Tasks). The runtime names it on stderr, in a process
 * that listens: its clients wait then. A tool (the CLI computing beside a child's pipe) delays no one, and a line there
 * was noise in every run. */
#define HELD_REPORT_MS 100
#define HELD_COOLDOWN_MS 10000
static int64_t held_limit_ms(void) {
    static _Atomic int64_t cached = -1;
    int64_t v = atomic_load_explicit(&cached, memory_order_relaxed);
    if (v >= 0) return v;
    const char *env = getenv("VOK_HELD_MS");
    v = (env && env[0]) ? strtoll(env, NULL, 10) : HELD_REPORT_MS;
    if (v < 0) v = 0;
    atomic_store_explicit(&cached, v, memory_order_relaxed);
    return v;
}
static _Atomic int64_t listening;
static _Atomic int64_t deadlines_active;
static pthread_mutex_t watch_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t watch_cond = PTHREAD_COND_INITIALIZER;
static int watch_started;
typedef int32_t (*BlockingWorkFn)(Vok_WorldServices *, Vok_NativeWork, void *, Vok_IOCallback, void *, Vok_IOOp **);
typedef int32_t (*ParallelSignalOpenFn)(Vok_WorldServices *, int, Vok_IOCallback, void *, Vok_IOOp **);
VOK_HOOK(BlockingWorkFn) blocking_work_hook;
VOK_HOOK(ParallelSignalOpenFn) parallel_signal_open_hook;

void vok_task_listening(int delta) {
    if (delta > 0) {
        atomic_store_explicit(&blocking_work_hook, vok_services_work, memory_order_release);
        atomic_store_explicit(&parallel_signal_open_hook, vok_services_signal_open, memory_order_release);
    }
    int64_t before = atomic_fetch_add_explicit(&listening, delta, memory_order_acq_rel);
    if (delta > 0 && before == 0) {
        pthread_mutex_lock(&watch_lock);
        pthread_cond_signal(&watch_cond);
        pthread_mutex_unlock(&watch_lock);
    }
}
/* Where a task's code is: its closure's site, or main for the process's root. */
static const char *site_of(const Vok_Task *task) { return task->site ? task->site : "main"; }
/* The name of the next task this thread spawns: the async function whose call starts it (its frame's name), which the
 * compiler passes before the call of vok/task's wrapper that spawns the task. */
static VOK_TLS const char *named;
void vok_task_named(const char *frame) { named = frame; }
/* The next task this thread spawns is one that nothing can join: the compiler passes it before a `spawn(f);` whose Task
 * nobody takes. Its record leaves when it ends. Kept until its spawner ended, as one that may still be joined is, a server's
 * loop held a record of each background sync it ever started. */
static VOK_TLS int unjoined;
void vok_task_unjoined(void) { unjoined = 1; }
/* The form of the next task this thread spawns: a Promise that its executor settles (vok_task_resolve), or the task of the timers, which
 * belongs to the World and has no limit of the task that sets the first timer. */
enum { FORM_PROMISE = 1, FORM_TIMERS = 2 };
static VOK_TLS int64_t next_form;
enum { STACK_SHIFTS = 4, STACK_SHIFT_BYTES = 640 };
int64_t vok_task_form(int32_t *status, Vok_Context *context, int64_t form) { (void)status; (void)context; next_form = form; return 0; }
/* Where the running task started, when it keeps old code for good: TABLE is its pin, a call's table (it started inside
 * a live call, as the task of an async call does), and no longer the newest. Said once for a task; NULL otherwise.
 * A server loop started by an async call answered with its first generation forever, and nothing said so
 * (app/generation, 2026-11-13). */
const char *vok_live_kept(void *table) {
    Vok_Scheduler *scheduler = here;
    if (!scheduler || !table || ((uintptr_t)table & 1u) || table == vok_live_snapshot()) return NULL;
    Vok_Task *task = scheduler->current;
    if (task->live_base != table || task->live_noted) return NULL;
    task->live_noted = 1;
    return site_of(task);
}
/* The tasks of the World that the running task delays: every live task and the root, without the running one (COUNTED:
 * it is still among them) and without those that only join another task. */
static int64_t delayed(Vok_Scheduler *scheduler, int counted) {
    return atomic_load_explicit(&scheduler->alive, memory_order_relaxed) + 1 - counted
        - atomic_load_explicit(&scheduler->joining, memory_order_relaxed);
}
/* What begins a line this runtime writes on standard error: the erase of a line that redraws in place there
 * (vok/progress sets System.LIVE_LINE), so the line takes its place and the next redraw comes below it. */
int64_t vok_atomic_global(int32_t *status, void *context, int64_t text, int64_t length);
static const char *over_live(void) {
    static const char name[] = "vok-live-line";
    static _Atomic int64_t found;
    int64_t cell = atomic_load_explicit(&found, memory_order_relaxed);
    if (!cell) {
        int32_t status = 0;
        cell = vok_atomic_global(&status, NULL, (int64_t)(intptr_t)name, (int64_t)sizeof name - 1);
        atomic_store_explicit(&found, cell, memory_order_relaxed);
    }
    return cell && atomic_load((_Atomic int64_t *)(intptr_t)cell) ? "\r\x1b[2K" : "";
}
/* The nanoseconds this thread has waited for a CPU since it began (Linux: the second number of its schedstat), or -1.
 * Read only for a slice that is long already. */
static int64_t cpu_wait_ns(void) {
#ifdef __linux__
    FILE *file = fopen("/proc/thread-self/schedstat", "re");
    if (!file) return -1;
    char line[128];
    char *got = fgets(line, sizeof line, file);
    fclose(file);
    if (!got) return -1;
    char *end; errno = 0;
    (void)strtoll(line, &end, 10);
    if (errno || end == line || (*end != ' ' && *end != '\t')) return -1;
    errno = 0;
    char *start = end;
    long long waited = strtoll(start, &end, 10);
    if (errno || end == start || (*end != 0 && *end != '\n' && *end != '\r' && *end != ' ' && *end != '\t')) return -1;
    return waited;
#else
    return -1;
#endif
}
/* The nanoseconds of CPU this thread has used. */
static int64_t cpu_used_ns(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t)) return 0;
    return (int64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}
/* Where thread TID is blocked, as "in NAME" with the file of a read or write: the system call its
 * /proc/self/task/TID/syscall names and the kernel function it sleeps in, or "" when it runs. The watchdog reads it for a slice that is
 * long already (blocked_note), so the notice of a task that held its thread says what it waited in. */
static void blocked_in(int tid, char *out, size_t capacity) {
    out[0] = 0;
#ifdef __linux__
    char path[64], line[160];
    snprintf(path, sizeof path, "/proc/self/task/%d/syscall", tid);
    FILE *file = fopen(path, "re");
    if (!file) return;
    if (!fgets(line, sizeof line, file)) line[0] = 0;
    fclose(file);
    long number = -1; unsigned long first = 0;
    /* The kernel function the thread sleeps in (wchan): a wait outside a system call is a page fault, and its function
     * says for what (rwsem_down_read_slowpath: the address space's lock; folio_wait_bit_common: a page from a file). */
    char at[64] = "";
    snprintf(path, sizeof path, "/proc/self/task/%d/wchan", tid);
    file = fopen(path, "re");
    if (file) { if (!fgets(at, sizeof at, file) || !strcmp(at, "0")) at[0] = 0; fclose(file); }
    char *end = line;
    errno = 0;
    number = strtol(line, &end, 10);
    if (errno || end == line || number < 0) {
        if (at[0]) snprintf(out, capacity, "in a page fault, at the kernel's %s", at);
        return;
    }
    first = strtoul(end, NULL, 16);
    const char *name = NULL; int of_file = 0;
    switch (number) {
        case SYS_futex: name = "futex (a lock, or a wait for another thread)"; break;
        case SYS_wait4: name = "wait4 (a wait for a child process)"; break;
        case SYS_read: name = "read"; of_file = 1; break;
        case SYS_write: name = "write"; of_file = 1; break;
        case SYS_pread64: name = "pread"; of_file = 1; break;
        case SYS_pwrite64: name = "pwrite"; of_file = 1; break;
        case SYS_fsync: name = "fsync"; of_file = 1; break;
        case SYS_fdatasync: name = "fdatasync"; of_file = 1; break;
        case SYS_ppoll: name = "ppoll"; break;
        case SYS_epoll_pwait: name = "epoll_pwait"; break;
        case SYS_io_uring_enter: name = "io_uring_enter"; break;
        case SYS_clock_nanosleep: name = "clock_nanosleep (a sleep of the thread)"; break;
        case SYS_nanosleep: name = "nanosleep (a sleep of the thread)"; break;
        case SYS_connect: name = "connect"; break;
        case SYS_openat: name = "openat"; break;
        case SYS_flock: name = "flock (a file lock)"; break;
        case SYS_mmap: name = "mmap"; break;
        case SYS_munmap: name = "munmap"; break;
        case SYS_madvise: name = "madvise"; break;
    }
    char numbered[32]; if (!name) { snprintf(numbered, sizeof numbered, "system call %ld", number); name = numbered; }
    char target[96] = "";
    if (of_file) {
        snprintf(path, sizeof path, "/proc/self/fd/%lu", first);
        const ssize_t n = readlink(path, target, sizeof target - 1);
        target[n > 0 ? n : 0] = 0;
    }
    snprintf(out, capacity, "in %s%s%s%s%s%s", name, target[0] ? " of " : "", target, at[0] ? ", at the kernel's " : "", at, "");
#else
    (void)tid; (void)capacity;
#endif
}
/* The one notice that a task held its thread: HAS is "has " while the task still runs, DETAIL what it did with
 * the time. */
static void held_notice(const char *has, int64_t id, const char *site, int64_t ms, const char *detail) {
    fprintf(stderr, "%svok: task %lld (%s) %sheld its thread for %lld ms%s "
        "while the other tasks of its World wait: "
        "a loop in it must suspend (Task.pause, Task.sleep, a receive)\n", over_live(), (long long)id, site, has,
        (long long)ms, detail);
}
static void held(Vok_Scheduler *scheduler, Vok_Task *self, int64_t now) {
    int64_t limit = held_limit_ms();
    if (limit <= 0) return;
    int64_t at = atomic_load_explicit(&scheduler->slice_at, memory_order_relaxed);
    if (at > now || now - at < limit || atomic_load_explicit(&listening, memory_order_relaxed) <= 0) return;
    /* A root with no live task (a Task.thread worker blocking on its disk) holds a thread no other task can use. */
    if (self == &scheduler->root && atomic_load_explicit(&scheduler->alive, memory_order_relaxed) == 0) return;
    /* A task that ended left the live ones; its joiners are counted as joining until they run. */
    if (delayed(scheduler, self == &scheduler->root || self->state != TASK_DONE) <= 0) return;
    int others = scheduler->ready && (scheduler->ready != self || self->next_ready);
    if (!others && !vok_services_io_pending(scheduler->services, 0)) return;
    /* The time the kernel kept the thread off a CPU is not the task's: on a loaded machine every task of a server
     * "held its thread" for 100 to 600 ms (a desktop under builds, 2026-11-11). The wait counted is the thread's since its
     * last long slice, at most this slice: a hold after many short delayed slices can pass unsaid once. */
    int64_t waited = cpu_wait_ns(), off = 0;
    if (waited >= 0) { off = (waited - scheduler->cpu_waited) / 1000000; scheduler->cpu_waited = waited; }
    if (off < 0) off = 0;
    if (off > now - at) off = now - at;
    if (now - at - off < limit) return;
    /* Rate-limit repeated notices per thread (10 s cooldown) so bursty compute never floods stderr with identical lines. */
    static VOK_TLS int64_t last_notice_ms = 0;
    static VOK_TLS int64_t suppressed = 0;
    if (last_notice_ms > 0 && now - last_notice_ms < HELD_COOLDOWN_MS) { suppressed++; return; }
    int64_t skipped = suppressed; suppressed = 0; last_notice_ms = now;
    /* What the slice was: computing, or blocked in the kernel (a file, a lock, memory). The CPU time is since the
     * first slice of the millisecond this one began in. */
    int64_t ran = (cpu_used_ns() - scheduler->cpu_ns) / 1000000;
    if (ran > now - at - off) ran = now - at - off;
    char seen[176] = "";
    pthread_mutex_lock(&watch_lock);
    if (scheduler->blocked_at == at) snprintf(seen, sizeof seen, ": %s", scheduler->blocked);
    else if (scheduler->phase_at == at && scheduler->phase_seen) snprintf(seen, sizeof seen, "; in %s", scheduler->phase_seen);
    pthread_mutex_unlock(&watch_lock);
    if (!seen[0]) {
        const char *phase = atomic_load_explicit(&scheduler->phase, memory_order_relaxed);
        if (phase && phase[0]) snprintf(seen, sizeof seen, "; in %s", phase);
    }
    char detail[360];
    if (skipped > 0) {
        snprintf(detail, sizeof detail, " (%lld ms computing, %lld ms blocked in the kernel%s; +%lld similar suppressed)",
                 (long long)ran, (long long)(now - at - off - ran), seen, (long long)skipped);
    } else {
        snprintf(detail, sizeof detail, " (%lld ms computing, %lld ms blocked in the kernel%s)",
                 (long long)ran, (long long)(now - at - off - ran), seen);
    }
    held_notice("", (long long)self->id, site_of(self), now - at - off, detail);
}
static void begin_slice(Vok_Scheduler *scheduler, Vok_Task *task, int64_t now) {
    atomic_store_explicit(&scheduler->slice_at, now, memory_order_relaxed);
    /* One read a millisecond at most: a read for each switch would cost more than the switch. */
    if (now != scheduler->cpu_at_ms) { scheduler->cpu_at_ms = now; scheduler->cpu_ns = cpu_used_ns(); }
    atomic_store_explicit(&scheduler->running, task->id, memory_order_relaxed);
    atomic_store_explicit(&scheduler->running_site, site_of(task), memory_order_relaxed);
}
/* The watchdog: a thread that names a task which still holds its thread after WATCH_HELD_MS while other tasks of its
 * World wait for it (delayed). held names only a task that reaches a switch, and a loop that never suspends reaches none.
 * A World is watched from its first spawn: one task alone delays no other. */
#define WATCH_HELD_MS 1000
/* A task that holds its thread this long without a wait, while others of a World that listens wait for it, ends with R016 at its
 * next loop: one request whose loop never ends stopped the whole server. VOK_HELD_END_MS sets it, 0 for no end. The root task,
 * and a thread blocked in the kernel, are left alone. */
#define HELD_END_MS 60000
static int64_t held_end_ms(void) {
    const char *given = getenv("VOK_HELD_END_MS");
    return given && given[0] ? strtoll(given, NULL, 10) : HELD_END_MS;
}
static Vok_Scheduler *watch_list;
static void *watch_loop(void *unused) {
    (void)unused; vok_signal_stack();
    int64_t end = held_end_ms();
    pthread_mutex_lock(&watch_lock);
    for (;;) {
        /* Park with zero CPU wakeups whenever no server is listening and no bounded deadline is active. */
        while (!watch_list || (atomic_load_explicit(&listening, memory_order_acquire) <= 0
            && atomic_load_explicit(&deadlines_active, memory_order_acquire) <= 0)) {
            pthread_cond_wait(&watch_cond, &watch_lock);
        }
        int64_t active_dl = atomic_load_explicit(&deadlines_active, memory_order_acquire);
        struct timespec until; clock_gettime(CLOCK_REALTIME, &until);
        until.tv_nsec += (active_dl > 0 ? 10 : 250) * 1000000;
        if (until.tv_nsec >= 1000000000) { until.tv_sec++; until.tv_nsec -= 1000000000; }
        pthread_cond_timedwait(&watch_cond, &watch_lock, &until);
        int64_t is_listening = atomic_load_explicit(&listening, memory_order_acquire);
        active_dl = atomic_load_explicit(&deadlines_active, memory_order_acquire);
        if (!watch_list || (is_listening <= 0 && active_dl <= 0)) continue;
        int64_t now = vok_clock_ms();
        for (Vok_Scheduler *each = watch_list; each; each = each->watch_next) {
            int64_t dl = atomic_load_explicit(&each->deadline_ms, memory_order_acquire);
            if (dl > 0 && now >= dl && each->context) {
                atomic_fetch_or_explicit((_Atomic int64_t *)&each->context->grants, VOK_GRANT_TIMEOUT, memory_order_relaxed);
            }
            if (is_listening <= 0) continue;
            int64_t at = atomic_load_explicit(&each->slice_at, memory_order_relaxed);
            /* A slice long enough to be reported: what its thread is blocked in or running, seen once (held says it). */
            if (at <= now && now - at >= HELD_REPORT_MS) {
                if (each->blocked_at != at) {
                    blocked_in(each->tid, each->blocked, sizeof each->blocked);
                    if (each->blocked[0]) each->blocked_at = at;
                }
                if (each->phase_at != at) {
                    const char *p = atomic_load_explicit(&each->phase, memory_order_relaxed);
                    if (p && p[0]) { each->phase_seen = p; each->phase_at = at; }
                }
            }
            if (at > now || now - at < WATCH_HELD_MS) continue;
            if (delayed(each, 1) <= 0 || atomic_load_explicit(&listening, memory_order_relaxed) <= 0) continue;
            /* Once a slice: what reports the fault then runs to its own end. */
            if (end > 0 && now - at >= end && at != each->watch_ended && each->context
                && atomic_load_explicit(&each->running, memory_order_relaxed) != 0) {
                char blocked[sizeof each->blocked] = ""; blocked_in(each->tid, blocked, sizeof blocked);
                if (!blocked[0]) {
                    _Atomic int64_t *grants = (_Atomic int64_t *)&each->context->grants;
                    each->watch_ended = at;
                    atomic_fetch_or_explicit(grants, VOK_GRANT_TIMEOUT, memory_order_seq_cst);
                    /* It left the thread just now: the limit is not for the task that runs next. */
                    if (atomic_load_explicit(&each->slice_at, memory_order_seq_cst) != at) {
                        atomic_fetch_and_explicit(grants, ~((int64_t)VOK_GRANT_TIMEOUT), memory_order_relaxed);
                    }
                }
            }
            if (at == each->watch_warned) continue;
            each->watch_warned = at;
            const char *phase = each->blocked_at == at ? NULL
                : (each->phase_at == at ? each->phase_seen : atomic_load_explicit(&each->phase, memory_order_relaxed));
            char detail[320];
            if (each->blocked_at == at) {
                snprintf(detail, sizeof detail, " and still runs, blocked %s", each->blocked);
            } else if (phase && phase[0]) {
                snprintf(detail, sizeof detail, " and still runs, in %s", phase);
            } else {
                snprintf(detail, sizeof detail, " and still runs");
            }
            const char *running_site = atomic_load_explicit(&each->running_site, memory_order_relaxed);
            held_notice("has ", (long long)atomic_load_explicit(&each->running, memory_order_relaxed),
                running_site ? running_site : "main", now - at, detail);
        }
    }
    pthread_mutex_unlock(&watch_lock);
    return NULL;
}
static void watch(Vok_Scheduler *scheduler) {
    if (scheduler->watching) return;
    task_fork_ensure();
    scheduler->watching = 1;
#ifdef __linux__
    scheduler->tid = (int)syscall(SYS_gettid);
#endif
    pthread_mutex_lock(&watch_lock);
    if (!watch_started) {
        pthread_t thread;
        if (!pthread_create(&thread, NULL, watch_loop, NULL)) { pthread_detach(thread); watch_started = 1; }
    }
    scheduler->watch_next = watch_list; watch_list = scheduler;
    pthread_cond_signal(&watch_cond);
    pthread_mutex_unlock(&watch_lock);
}
static void unwatch(Vok_Scheduler *scheduler) {
    if (!scheduler->watching) return;
    pthread_mutex_lock(&watch_lock);
    for (Vok_Scheduler **at = &watch_list; *at; at = &(*at)->watch_next) {
        if (*at == scheduler) { *at = scheduler->watch_next; break; }
    }
    pthread_mutex_unlock(&watch_lock);
}
/* The profile's id of TASK, given at its first use while the process records (a task spawned before a recording
 * started has none). */
static uint64_t profile_of(Vok_Task *task) {
    if (!task->profile_id) task->profile_id = vok_profile_id();
    return task->profile_id;
}
/* The profile's view of a switch: SELF stops (why, from its state), NEXT runs with its span. */
static void profile_stop(Vok_Task *self) {
    vok_profile_task = profile_of(self); self->profile_span = vok_profile_span;
    vok_profile_stop(self->state == TASK_DONE ? PROFILE_RAN_DONE : self->state == TASK_PARKED ? PROFILE_RAN_PARK : PROFILE_RAN_YIELD);
}
static void profile_run(Vok_Task *next) {
    if (!vok_profile_on) return;
    vok_profile_stack_low = next->stack ? (int64_t)(uintptr_t)next->stack : 0;
    vok_profile_stack_high = next->stack ? (int64_t)(uintptr_t)((char *)next->stack + next->stack_size) : 0;
    vok_profile_run(profile_of(next), next->profile_span);
}
static Vok_Task *lookup(Vok_Scheduler *scheduler, int64_t id);
enum { UNHEARD_LOST = 2, IDLE_TURNS = 1 << 16 };
/* The turn of TASK in the ready queue (react): its Promise.all goes on, right now, when it was the last one or the first that failed. */
static void reacts(Vok_Scheduler *scheduler, Vok_Task *task) {
    Vok_Task *all = lookup(scheduler, task->gathered_by); task->joiners--; task->gathered_by = 0;
    if (!all || all->gathering <= 0) return;
    all->gathering--;
    if (task->fault || task->rejected) { if (!all->gathered_first) all->gathered_first = task->id; }
    if ((all->gathered_first || !all->gathering) && all->state == TASK_PARKED) enqueue_first(all);
}
static void unheard_leave(Vok_Scheduler *scheduler, Vok_Task *task) {
    Vok_Task *before = NULL;
    for (Vok_Task *one = scheduler->unheard; one; before = one, one = one->next_waiter) {
        if (one != task) continue;
        if (before) before->next_waiter = task->next_waiter; else scheduler->unheard = task->next_waiter;
        if (scheduler->unheard_tail == task) scheduler->unheard_tail = before;
        break;
    }
    task->next_waiter = NULL; task->unheard = 0;
}
static void unheard_enter(Vok_Scheduler *scheduler, Vok_Task *task) {
    if (scheduler->unheard) scheduler->unheard_tail->next_waiter = task; else scheduler->unheard = task;
    scheduler->unheard_tail = task; task->next_waiter = NULL; task->unheard = 1;
}
static void retire(Vok_Scheduler *scheduler, Vok_Task *task);
static void keep_ended(Vok_Scheduler *scheduler, Vok_Task *task);
/* No task is ready, and nobody waits for those that failed: as Node, the program ends with the report of the first one. One whose
 * rejection is a value still runs, to make it a fault with its text (sdk/core/task.vok refused). A server reports it and goes on. */
static void lose(Vok_Scheduler *scheduler) {
    Vok_Task *task = scheduler->unheard; scheduler->unheard = scheduler->unheard_tail = NULL;
    while (task) {
        Vok_Task *next = task->next_waiter; task->next_waiter = NULL;
        if (task->state != TASK_DONE) { task->unheard = UNHEARD_LOST; enqueue(task); task = next; continue; }
        task->unheard = 0; char *report = task->report; if (!task->shared) task->report = NULL;
        if (scheduler->serving || scheduler->exits) {
            fflush(stdout); if (report) fputs(report, stderr);
            if (!task->unjoined) fprintf(stderr, "vok: nothing awaited the async call that failed, of %s\n", site_of(task));
            fflush(stderr);
        }
        if (scheduler->exits && !scheduler->serving) { printf("runtime R%03d\n", task->fault); fflush(NULL); _Exit(1); }
        if (scheduler->serving || scheduler->lost) { if (!task->shared) free(report); }
        else { scheduler->lost = report ? (task->shared ? strdup(report) : report) : strdup(""); vok_task_wake(&scheduler->root); }
        if (task->shared) task->reported = 1;
        if (task->unjoined && !task->shared) retire(scheduler, task);
        else if (task->handed) keep_ended(scheduler, task);
        task = next;
    }
}
static void schedule(Vok_Scheduler *scheduler) {
    Vok_Task *self = scheduler->current; int64_t now = vok_clock_ms();
    scheduler->turns++;
    held(scheduler, self, now);
    if (vok_profile_on) profile_stop(self);
    for (;;) {
        if (scheduler->idler && !scheduler->idler_last && scheduler->turns - scheduler->idler_since > IDLE_TURNS) {
            Vok_Task *idler = scheduler->idler; scheduler->idler = NULL; enqueue_first(idler);
        }
        Vok_Task *next = dequeue(scheduler);
        if (next && next->state == TASK_DONE) { reacts(scheduler, next); continue; }
        if (!next && scheduler->unheard) { lose(scheduler); continue; }
        if (!next && scheduler->idler && !scheduler->idler_last) { Vok_Task *idler = scheduler->idler; scheduler->idler = NULL; enqueue(idler); continue; }
        if (next == self) { self->state = TASK_RUNNING; begin_slice(scheduler, self, now); profile_run(self); return; }
        if (next) { begin_slice(scheduler, next, now); profile_run(next); switch_to(scheduler, next); return; }
        if (vok_replay_mode == VOK_REPLAY_REPLAY) { if (vok_replay_deliver(scheduler, 0, 0, 1)) continue; }
        else if (vok_services_io_pending(scheduler->services, 0)) {
            /* No task runs while the World waits: the watchdog must not count the wait as held. */
            atomic_store_explicit(&scheduler->slice_at, INT64_MAX, memory_order_relaxed);
            trim_spares(scheduler, now);
            vok_replay_batch_begin(); vok_services_run(scheduler->services, 1); vok_replay_batch_end(0, 0);
            now = vok_clock_ms(); continue;
        }
        if (scheduler->idler) { Vok_Task *idler = scheduler->idler; scheduler->idler = NULL; enqueue(idler); continue; }
        if (scheduler->settling && scheduler->root.state == TASK_PARKED && self != &scheduler->root) { scheduler->root.deadlocked = 1; enqueue(&scheduler->root); continue; }
        /* Nothing is ready and no I/O is pending: every parked task waits on
         * another parked task. Wake one of them (this one when it waits). */
        if (self->state == TASK_PARKED) { self->deadlocked = 1; self->state = TASK_RUNNING; begin_slice(scheduler, self, now); profile_run(self); return; }
        Vok_Task *stuck = NULL;
        for (int64_t i = 0; i < scheduler->capacity && !stuck; i++)
            if (scheduler->table[i] && scheduler->table[i]->state == TASK_PARKED) stuck = scheduler->table[i];
        if (!stuck && scheduler->root.state == TASK_PARKED) stuck = &scheduler->root;
        if (!stuck) abort(); /* a finished task with nothing left to run: impossible */
        stuck->deadlocked = 1; enqueue(stuck);
    }
}

Vok_Task *vok_task_current(Vok_Context *context) {
    Vok_Scheduler *scheduler = of(context);
    return scheduler ? scheduler->current : NULL;
}
int vok_task_cancelled(Vok_Task *task) { return task && task->cancelled && !task->finishing && !task->shield; }
void vok_task_wake(Vok_Task *task) {
    if (task && task->state == TASK_PARKED) {
        if (vok_profile_on) vok_profile_wake(profile_of(task));
        vok_replay_woke(task->id); enqueue(task);
    }
}
static Vok_Task *lookup(Vok_Scheduler *scheduler, int64_t id);
int64_t vok_task_id_of(Vok_Context *context) { Vok_Scheduler *scheduler = of(context); return scheduler ? scheduler->current->id : -1; }
/* Task.stackTop: the address above the stack that runs now, the task's or the thread's own (memory.vok threadStack, 0 where
 * the system does not tell it). */
uint64_t vok_task_stack_top(int32_t *status, Vok_Context *context) {
    (void)status; Vok_Scheduler *scheduler = of(context);
    if (!scheduler || scheduler->current == &scheduler->root || !scheduler->current->stack) return (uint64_t)vok_thread_stack_top();
    return (uint64_t)(uintptr_t)((char *)scheduler->current->stack + scheduler->current->stack_size);
}
void vok_task_wake_id(void *opaque, int64_t id) {
    Vok_Scheduler *scheduler = opaque; Vok_Task *task = id == 0 ? &scheduler->root : lookup(scheduler, id);
    if (task && task->state == TASK_PARKED) {
        if (vok_profile_on) vok_profile_wake(profile_of(task));
        task->replay_woken = 1; enqueue(task);
    }
}
static int32_t park_task(Vok_Scheduler *scheduler, int cancellable) {
    Vok_Task *self = scheduler->current;
    if (cancellable && vok_task_cancelled(self)) return VOK_FAULT_CANCELLED;
    self->state = TASK_PARKED; schedule(scheduler);
    if (scheduler->lost && self == &scheduler->root && cancellable) return vok_fault_because(VOK_FAULT_ASSERTION, scheduler->lost);
    if (self->deadlocked) { self->deadlocked = 0; return vok_fault_because(VOK_FAULT_DEADLOCK, "every task of this thread waits and nothing can wake one: the task waits on a channel, a join or a cell that no running task will fill"); }
    return cancellable && vok_task_cancelled(self) ? VOK_FAULT_CANCELLED : 0;
}
int32_t vok_task_park(Vok_Context *context) {
    Vok_Scheduler *scheduler = of(context);
    return scheduler ? park_task(scheduler, 1) : refuse(NO_TASKS);
}
void vok_task_settle(Vok_Context *context) {
    Vok_Scheduler *scheduler = of(context);
    if (scheduler) park_task(scheduler, 0);
}
typedef struct { Vok_Task *task; int done; int32_t status; } Blocked;
static void unblocked(void *user, Vok_IOResult result) {
    Blocked *blocked = user; blocked->status = result.status; blocked->done = 1; vok_task_wake(blocked->task);
}
/* WORK(STATE), a call that can block in the kernel, and its result (a path call: open, stat, mkdir, rename and remove
 * took 50 to 350 ms each on NFS, 2026-11-12). In a program that listens, a thread with another task that would wait
 * gives the call to the I/O pool and parks its task, so the others run meanwhile; the task is not cancelled in it,
 * since WORK reads the caller's frame. Elsewhere the call runs here: a tool's task pays no thread hop. */
int32_t vok_task_blocking(Vok_NativeWork work, void *state) {
    Vok_Scheduler *scheduler = here;
    if (!scheduler || atomic_load_explicit(&listening, memory_order_acquire) <= 0 || delayed(scheduler, 1) <= 0) return work(state);
    BlockingWorkFn submit = atomic_load_explicit(&blocking_work_hook, memory_order_acquire);
    if (!submit) return work(state);
    Blocked blocked = {scheduler->current, 0, 0}; Vok_IOOp *operation = NULL;
    if (submit(scheduler->world, work, state, unblocked, &blocked, &operation)) return work(state);
    blocked.task->waits = "parked in a call that names a path";
    while (!blocked.done) park_task(scheduler, 0);
    blocked.task->waits = NULL;
    return blocked.status;
}
static void parallel_woke(void *user, Vok_IOResult result) {
    (void)result; Vok_ParallelWait *wait = user; wait->done = 1; vok_task_wake(wait->task);
}
/* In a listening World with other tasks that would wait, Task.parallel parks this task instead of computing on the
 * event-loop thread; non-cancellable because pool threads read the caller's frame (as in vok_task_blocking). */
Vok_IOOp *vok_task_parallel_open(Vok_ParallelWait *wait) {
    Vok_Scheduler *scheduler = here;
    if (!scheduler || vok_replay_mode == VOK_REPLAY_REPLAY
        || atomic_load_explicit(&listening, memory_order_acquire) <= 0
        || delayed(scheduler, 1) <= 0) return NULL;
    ParallelSignalOpenFn open_sig = atomic_load_explicit(&parallel_signal_open_hook, memory_order_acquire);
    if (!open_sig) return NULL;
    wait->task = scheduler->current; wait->done = 0;
    Vok_IOOp *signal = NULL;
    if (open_sig(scheduler->world, 0, parallel_woke, wait, &signal)) return NULL;
    return signal;
}
void vok_task_parallel_park(Vok_ParallelWait *wait) {
    Vok_Scheduler *scheduler = here;
    wait->task->waits = "parked in Task.parallel";
    while (!wait->done) park_task(scheduler, 0);
    wait->task->waits = NULL;
}
/* Who holds a taken Ref. The heap marks a taken object with its taker (1: the root; else the task's slot + 2) and
 * says whose mark a busy answer met; the fault of that answer (R-40203, process.c) then names the task and what it
 * does. Without it the report named only the second task: a database started twice and a store taken twice
 * (2026-11-12) each took a session to trace to the task parked in a path call. */
static VOK_TLS int64_t busy_mark;
int64_t vok_task_taker(void) {
    Vok_Scheduler *scheduler = here;
    return scheduler && scheduler->current != &scheduler->root ? scheduler->current->slot + 2 : 1;
}
void vok_task_busy(int64_t mark) { busy_mark = mark; }
int64_t vok_task_phase(int64_t phase) {
    Vok_Scheduler *scheduler = here;
    if (!scheduler) return 0;
    const char *prev = atomic_exchange_explicit(&scheduler->phase, (const char *)(uintptr_t)phase, memory_order_relaxed);
    return (int64_t)(uintptr_t)prev;
}
typedef void (*Vok_HeapHookFn)(int64_t, int64_t, int64_t);
VOK_HOOK(Vok_HeapHookFn) heap_collect_hook;
void vok_heap_register_collect(Vok_HeapHookFn fn) {
    atomic_store_explicit(&heap_collect_hook, fn, memory_order_release);
}
int32_t vok_heap_collect_if_used(Vok_Heap *heap, Vok_Context *context, uint64_t *reclaimed) {
    if (reclaimed) *reclaimed = 0;
    if (!heap) return 0;
    Vok_HeapHookFn fn = atomic_load_explicit(&heap_collect_hook, memory_order_acquire);
    if (!fn) return 0;
    struct { int32_t status; uint32_t pad; uint64_t reclaimed; } out = {0, 0, 0};
    fn((int64_t)(intptr_t)heap, (int64_t)(intptr_t)context, (int64_t)(intptr_t)&out);
    if (reclaimed) *reclaimed = out.reclaimed;
    return out.status;
}
void vok_heap_call_visit_fields(Vok_HeapHookFn fn, int64_t heap, int64_t type, uint64_t each, int64_t user) {
    uint64_t pair[2] = {each, (uint64_t)user};
    fn(heap, type, (int64_t)(intptr_t)pair);
}
void vok_task_running(char *text, size_t size) {
    Vok_Scheduler *scheduler = here;
    if (size) text[0] = 0;
    if (!scheduler || !scheduler->current) return;
    if (scheduler->current == &scheduler->root) snprintf(text, size, "main");
    else snprintf(text, size, "task %lld (%s)", (long long)scheduler->current->id, site_of(scheduler->current));
}
const char *vok_task_holder(void) {
    static VOK_TLS char text[384];
    Vok_Scheduler *scheduler = here; int64_t mark = busy_mark;
    busy_mark = 0; text[0] = 0;
    if (mark <= 0 || !scheduler) return text;
    Vok_Task *task = mark == 1 ? &scheduler->root : mark - 2 < scheduler->capacity ? scheduler->table[mark - 2] : NULL;
    if (!task || task->slot != (mark == 1 ? task->slot : mark - 2)) { snprintf(text, sizeof(text), "; the task that took it has ended"); return text; }
    const char *does = task == scheduler->current ? "this task, in a take it has not stored"
        : task->waits ? task->waits : task->state == TASK_PARKED ? "parked (a read, a join, a sleep or a channel)" : task->state == TASK_HELD ? "held (a Promise that nothing resolved yet)" : "ready to run";
    if (mark == 1) snprintf(text, sizeof(text), "; taken by main, %s", does);
    else snprintf(text, sizeof(text), "; taken by task %lld (%s), %s", (long long)task->id, site_of(task), does);
    return text;
}
int32_t vok_task_yield(Vok_Context *context) {
    Vok_Scheduler *scheduler = of(context);
    if (!scheduler) return refuse(NO_TASKS);
    if (vok_task_cancelled(scheduler->current)) return VOK_FAULT_CANCELLED;
    /* Let the loop deliver completions that are already due, then the others run. */
    scheduler->yields++;
    if (vok_replay_mode == VOK_REPLAY_REPLAY) vok_replay_deliver(scheduler, 1, scheduler->yields, 0);
    else if (vok_services_io_pending(scheduler->services, 1)) {
        vok_replay_batch_begin(); vok_services_run(scheduler->services, 0); vok_replay_batch_end(1, scheduler->yields);
    }
    enqueue(scheduler->current); schedule(scheduler);
    return vok_task_cancelled(scheduler->current) ? VOK_FAULT_CANCELLED : 0;
}

/* The call of an async function (sdk/core/task.vok started): the task ID, spawned just now, runs at once, and its caller is the next
 * after its first wait or its end, ahead of every other task. A yield put the caller behind the others: a call inside a call then
 * started only after the outer caller had gone on. A task that is not the last one made ready is started by a yield.
 * ID below 0 is the task -ID, which is the program's (an async call of a .ts file). */
int64_t vok_task_start(int32_t *status, Vok_Context *context, int64_t id) {
    Vok_Scheduler *scheduler = of(context); Vok_Task *task = scheduler ? lookup(scheduler, id < 0 ? -id : id) : NULL;
    if (task && id < 0) task->program = 1;
    if (!task || task->state != TASK_READY || task != scheduler->ready_tail) { *status = vok_task_yield(context); return 0; }
    if (vok_task_cancelled(scheduler->current)) { *status = VOK_FAULT_CANCELLED; return 0; }
    if (scheduler->ready == task) { scheduler->ready = scheduler->ready_tail = NULL; }
    else if (scheduler->before_tail && scheduler->before_tail->next_ready == task) { scheduler->ready_tail = scheduler->before_tail; scheduler->ready_tail->next_ready = NULL; }
    else { *status = vok_task_yield(context); return 0; }
    enqueue_first(scheduler->current); enqueue_first(task); schedule(scheduler);
    if (vok_task_cancelled(scheduler->current)) *status = VOK_FAULT_CANCELLED;
    return 0;
}
/* `resolve` of a Promise's executor: its held task ID runs here to its end, and those that wait for it are ready from now. The timers' task,
 * held between two timers, is ready again. False when it is not held: a second resolve does nothing. */
int64_t vok_task_resolve(int32_t *status, Vok_Context *context, int64_t id) {
    (void)status; Vok_Scheduler *scheduler = of(context); Vok_Task *task = scheduler ? lookup(scheduler, id) : NULL;
    if (!task || task->state != TASK_HELD) return 0;
    if (task->started) { enqueue(task); return 1; }
    enqueue_first(scheduler->current); enqueue_first(task); schedule(scheduler);
    return 1;
}
/* TASK failed and nobody waited for it; now somebody does: it ends (a rejection that is a value), and the caller goes on. */
static void hear(Vok_Scheduler *scheduler, Vok_Task *task) {
    unheard_leave(scheduler, task);
    if (task->state != TASK_PARKED) return;
    enqueue_first(scheduler->current); enqueue_first(task); schedule(scheduler);
}
/* The running task, an async body, failed. 0 when somebody waits for it, or as soon as somebody does; 1 when no task is ready any more and
 * nobody did: it then faults with what it threw (sdk/core/task.vok refused). */
int64_t vok_task_unheard(int32_t *status, Vok_Context *context) {
    (void)status; Vok_Scheduler *scheduler = of(context); if (!scheduler) return 0;
    Vok_Task *self = scheduler->current;
    self->rejected = 1;
    if (!self->program || self->waiters || self->gathered_by || self->heard || self->cancelled) return 0;
    unheard_enter(scheduler, self); self->state = TASK_PARKED; schedule(scheduler);
    const int lost = self->unheard == UNHEARD_LOST; if (self->unheard == 1) unheard_leave(scheduler, self);
    self->unheard = 0;
    return lost && !self->cancelled;
}
/* Promise.all, in its own task: it counts the Promise of the task ID. 1 when it cannot: another one counts it, or its task is over. */
int64_t vok_task_gather(int32_t *status, Vok_Context *context, int64_t id) {
    (void)status; Vok_Scheduler *scheduler = of(context); Vok_Task *task = scheduler ? lookup(scheduler, id) : NULL;
    if (!task || task == scheduler->current || task->gathered_by) return 1;
    scheduler->current->gathering++; task->gathered_by = scheduler->current->id;
    if (task->unheard) hear(scheduler, task);
    else if (task->state == TASK_DONE) react(scheduler, task);
    return 0;
}
/* Promise.all: waits until each one it gathered has ended, or one failed: 0, or the first that failed. */
int64_t vok_task_gathered(int32_t *status, Vok_Context *context) {
    Vok_Scheduler *scheduler = of(context); if (!scheduler) { *status = refuse(NO_TASKS); return 0; }
    Vok_Task *self = scheduler->current;
    while (self->gathering > 0 && !self->gathered_first) {
        int32_t fault = park_task(scheduler, 1); if (fault) { self->gathering = 0; *status = fault; return 0; }
    }
    int64_t first = self->gathered_first; self->gathering = 0; self->gathered_first = 0;
    return first;
}
/* Promise.all of a .ts file failed: the task ID goes on, nobody takes its result, and its failure is seen to. Below 0: a later await may take it. */
int64_t vok_task_leave(int32_t *status, Vok_Context *context, int64_t id) {
    (void)status; Vok_Scheduler *scheduler = of(context); const int kept_id = id < 0; Vok_Task *task = scheduler ? lookup(scheduler, kept_id ? -id : id) : NULL;
    if (!task) return 0;
    const int kept = kept_id || task->shared;
    task->heard = 1; if (!kept) task->unjoined = 1; if (task->unheard) hear(scheduler, task);
    else if (task->state == TASK_DONE && !kept) { free(task->report); task->report = NULL; retire(scheduler, task); }
    return 0;
}
/* The timers' task waits until no other task is ready, as Node runs the next timer when no microtask is left; LAST: and no I/O is pending,
 * for a fake clock. Tasks that are ready again and again do not hold the timers for ever (IDLE_TURNS). -1 when it is cancelled. */
int64_t vok_task_idle(int32_t *status, Vok_Context *context, int64_t last) {
    Vok_Scheduler *scheduler = of(context); if (!scheduler) { *status = refuse(NO_TASKS); return 0; }
    if (!last && !scheduler->ready && !scheduler->unheard) return 0;
    scheduler->idler = scheduler->current; scheduler->idler_since = scheduler->turns; scheduler->idler_last = last != 0;
    int32_t fault = park_task(scheduler, 1); if (scheduler->idler == scheduler->current) scheduler->idler = NULL;
    return fault ? -1 : 0;
}
/* The timers' task has no timer: it is held until vok_task_resolve. -1 when it is cancelled. */
int64_t vok_task_rest(int32_t *status, Vok_Context *context) {
    Vok_Scheduler *scheduler = of(context); if (!scheduler) { *status = refuse(NO_TASKS); return 0; }
    Vok_Task *self = scheduler->current; if (vok_task_cancelled(self)) return -1;
    if (scheduler->settling) vok_task_wake(&scheduler->root);
    self->state = TASK_HELD; schedule(scheduler);
    return vok_task_cancelled(self) ? -1 : 0;
}
/* This World serves requests: a failure that nobody took is reported, and the others go on. */
int64_t vok_task_serving(int32_t *status, Vok_Context *context) {
    (void)status; Vok_Scheduler *scheduler = of(context); if (scheduler) scheduler->serving = 1;
    return 0;
}
static Vok_Task *lookup(Vok_Scheduler *scheduler, int64_t id) {
    int64_t slot = (id & UINT32_MAX) - 1;
    Vok_Task *task = id >= 1 && slot >= 0 && slot < scheduler->capacity ? scheduler->table[slot] : NULL;
    return task && task->id == id ? task : NULL;
}
/* The first that waited runs first; the list holds the last one first. */
static void wake_waiters(Vok_Task *task) {
    Vok_Task *waiter = NULL;
    while (task->waiters) { Vok_Task *one = task->waiters; task->waiters = one->next_waiter; one->next_waiter = waiter; waiter = one; }
    while (waiter) { Vok_Task *next = waiter->next_waiter; waiter->next_waiter = NULL; vok_task_wake(waiter); waiter = next; }
}
static void unwait(Vok_Task *task, Vok_Task *waiter) {
    for (Vok_Task **link = &task->waiters; *link; link = &(*link)->next_waiter)
        if (*link == waiter) { *link = waiter->next_waiter; waiter->next_waiter = NULL; return; }
}
/* Wait until `task` is done; a finishing parent waits even when cancelled. */
static int32_t await_done(Vok_Scheduler *scheduler, Vok_Task *task, int cancellable) {
    Vok_Task *self = scheduler->current;
    while (task->state != TASK_DONE) {
        self->next_waiter = task->waiters; task->waiters = self;
        if (task->unheard == 1) { unheard_leave(scheduler, task); enqueue_first(task); }
        if (vok_profile_on) { vok_profile_reason = PROFILE_FOR_JOIN; vok_profile_resource = (int64_t)profile_of(task); }
        task->joiners++; atomic_fetch_add_explicit(&scheduler->joining, 1, memory_order_relaxed);
        int32_t status = park_task(scheduler, cancellable);
        atomic_fetch_sub_explicit(&scheduler->joining, 1, memory_order_relaxed); task->joiners--;
        /* Woken by something else than its end (a cancel, a parent that ends): left in the list, SELF would be put in
         * it twice, and the waiters behind it lost. */
        if (task->state != TASK_DONE) unwait(task, self);
        if (status) return status;
    }
    return 0;
}
/* The slot of a record leaving the table: its generation moves on, so the
 * id it had is never found again, and the next spawn reuses it. */
static void release_slot(Vok_Scheduler *scheduler, Vok_Task *task) {
    if (task->slot < 0) return;
    scheduler->table[task->slot] = NULL; 
    /* 31 bits, for an id is a positive i64: past them the slot's ids were refused as ended. */
    scheduler->generations[task->slot] = (scheduler->generations[task->slot] + 1) & INT32_MAX;
    if (scheduler->free_count == scheduler->free_capacity) {
        int64_t capacity = scheduler->free_capacity ? scheduler->free_capacity * 2 : TASK_TABLE_INITIAL_CAPACITY;
        int64_t *grown = realloc(scheduler->free_slots, (size_t)capacity * sizeof(*grown));
        if (grown) { scheduler->free_slots = grown; scheduler->free_capacity = capacity; }
    }
    /* Without room the slot just stays unused. */
    if (scheduler->free_count < scheduler->free_capacity) scheduler->free_slots[scheduler->free_count++] = task->slot;
    task->slot = -1;
}
static void forget_children(Vok_Scheduler *scheduler, Vok_Task *parent);
/* Free a finished record and its children's: their stacks are gone already. A child that another task still waits for
 * leaves its parent and is freed after that task woke (free_retired). */
static void forget(Vok_Scheduler *scheduler, Vok_Task *child) {
    forget_children(scheduler, child);
    if (child->drop) child->drop(scheduler->context, child->box, !child->started ? VOK_TASK_DROP_CLOSURE : child->fault == 0 && !child->taken ? VOK_TASK_DROP_RESULT : VOK_TASK_DROP_EMPTY);
    vok_heap_release_hold(&child->closure_hold); vok_heap_release_hold(&child->result_hold);
    /* A fault nobody joined is printed, as a thread's is (thread_at_end): freed unread, it vanished, and a fault in a
     * background task was found only by counters. A join moves the report away first. */
    if (child->report) {
        if (!child->reported) { fflush(stdout); fputs(child->report, stderr); fflush(stderr); }
        free(child->report); child->report = NULL;
    }
    if (child->box) vok_buffer_free(scheduler->context, child->box);
    release_slot(scheduler, child);
    /* A record retired right after it finished can still be the zombie whose
     * stack reap would release: released here, never touched after free. */
    if (scheduler->zombie == child) scheduler->zombie = NULL;
    release_stack(child);
    /* A task that never ran still holds its pin (and a parked one its table). */
    vok_live_unpin(child->live_base);
    if (child->live_parked) vok_live_unpin(child->live_generation);
    vok_value_code_release(child->closure_layout);
    free(child);
}
static void forget_children(Vok_Scheduler *scheduler, Vok_Task *parent) {
    Vok_Task *child = parent->children; parent->children = NULL;
    while (child) {
        Vok_Task *next = child->sibling;
        if (child->joiners) {
            release_slot(scheduler, child);
            child->sibling = scheduler->retired; child->previous_sibling = NULL; scheduler->retired = child;
        } else forget(scheduler, child);
        child = next;
    }
}
/* A done record whose join or take was its last use: out of its parent's
 * list and the table now, freed at the next task call, after the caller
 * has loaded the result from its box. */
static void retire(Vok_Scheduler *scheduler, Vok_Task *task) {
    if (task->previous_sibling) task->previous_sibling->sibling = task->sibling;
    else task->parent->children = task->sibling;
    if (task->sibling) task->sibling->previous_sibling = task->previous_sibling;
    release_slot(scheduler, task);
    task->sibling = scheduler->retired; task->previous_sibling = NULL; scheduler->retired = task;
}
static void free_retired_threads(Vok_Scheduler *scheduler);
static void free_retired(Vok_Scheduler *scheduler) {
    Vok_Task *task = scheduler->retired; scheduler->retired = NULL;
    while (task) {
        Vok_Task *next = task->sibling;
        /* Another joiner still parked on it reads it when it wakes: kept till then. */
        if (task->joiners) { task->sibling = scheduler->retired; scheduler->retired = task; } else forget(scheduler, task);
        task = next;
    }
    free_retired_threads(scheduler);
}
/* Structured end of a task: cancel and await every unfinished child. */
enum { KEPT_ENDED = 4096 };
/* TASK of the program ended, and its parent has too. A later await may still take its result (a Promise that a cache holds), so the last
 * KEPT_ENDED of them stay; before that it leaves (an already-settled shared Promise holds its outcome in _kept; an unread one evicted past
 * KEPT_ENDED faults R014 if read later, keeping abandoned program Promises bounded). */
static void keep_ended(Vok_Scheduler *scheduler, Vok_Task *task) {
    if (!scheduler->kept) scheduler->kept = calloc(KEPT_ENDED, sizeof(*scheduler->kept));
    if (!scheduler->kept) return;
    int64_t *place = &scheduler->kept[scheduler->kept_at++ % KEPT_ENDED]; Vok_Task *old = lookup(scheduler, *place);
    if (old && old->state == TASK_DONE && !old->unheard && !old->joiners) retire(scheduler, old);
    *place = task->id;
}
/* The children of SELF that are the program's go to its root and run on (an async call of a .ts file, as in Node): on the World's budget, with
 * no limit of the call that started them. */
static void hand_over(Vok_Scheduler *scheduler, Vok_Task *self) {
    Vok_Task *root = &scheduler->root; if (self == root) return;
    for (Vok_Task *child = self->children, *next; child; child = next) {
        next = child->sibling;
        if (!child->program || child->taken) continue;
        if (child->previous_sibling) child->previous_sibling->sibling = next; else self->children = next;
        if (next) next->previous_sibling = child->previous_sibling;
        child->parent = root; child->previous_sibling = NULL; child->sibling = root->children; root->children = child;
        if (child->sibling) child->sibling->previous_sibling = child;
        child->deadline_ms = 0; child->fuel_remaining = 0; child->handed = 1;
        if (child->state == TASK_DONE && !child->unheard) keep_ended(scheduler, child);
    }
}
static void finish_children(Vok_Scheduler *scheduler, Vok_Task *self) {
    self->finishing = 1; hand_over(scheduler, self);
    for (Vok_Task *child = self->children; child; child = child->sibling)
        if (child->state != TASK_DONE) { child->cancelled = 1; if (child->state == TASK_HELD) enqueue(child); else if (!child->shield) vok_task_wake(child); }
    /* From the head after each wait: another task may join (retire) a child meanwhile. */
    for (;;) {
        Vok_Task *child = self->children;
        while (child && child->state == TASK_DONE) child = child->sibling;
        if (!child) break;
        await_done(scheduler, child, 0);
    }
}
void vok_task_defer(Vok_Context *context, Vok_TaskDefer *defer) {
    Vok_Task *task = vok_task_current(context);
    if (task && task->module_making) { defer->task = NULL; vok_task_defer_root(context, defer); return; }
    defer->task = task; defer->previous = NULL; defer->next = task ? task->deferred : NULL;
    if (defer->next) defer->next->previous = defer;
    if (task) task->deferred = defer;
}
void vok_task_undefer(Vok_TaskDefer *defer) {
    if (!defer->task) return;
    if (defer->previous) defer->previous->next = defer->next; else defer->task->deferred = defer->next;
    if (defer->next) defer->next->previous = defer->previous;
    defer->task = NULL; defer->previous = defer->next = NULL;
}
/* Gives DEFER to its thread's root task: what it holds outlives the task that made it and closes when the thread ends
 * (Task.lasting, Stream.last). False outside a scheduler; DEFER is then unchanged. */
int vok_task_defer_root(Vok_Context *context, Vok_TaskDefer *defer) {
    Vok_Scheduler *scheduler = of(context);
    if (!scheduler) return 0;
    Vok_Task *root = &scheduler->root;
    vok_task_undefer(defer);
    /* While the root task runs a Task.contained, what is given to the thread goes behind its mark: a fault there closes
     * what is newer than the mark, and this is not the call's. */
    Vok_TaskDefer *mark = scheduler->root_mark;
    if (mark && mark != defer) {
        defer->task = root; defer->previous = mark; defer->next = mark->next;
        if (defer->next) defer->next->previous = defer;
        mark->next = defer;
        return 1;
    }
    defer->task = root; defer->previous = NULL; defer->next = root->deferred;
    if (defer->next) defer->next->previous = defer;
    root->deferred = defer;
    return 1;
}
static void run_deferred(Vok_Scheduler *scheduler, Vok_Task *self) {
    /* A cancelled task ran no `finally`: the bounded calls it was in end here, or the watchdog looked for them for good. */
    if (self->deadlines) { atomic_fetch_sub_explicit(&deadlines_active, self->deadlines, memory_order_acq_rel); self->deadlines = 0; }
    while (self->deferred) { Vok_TaskDefer *defer = self->deferred; vok_task_undefer(defer); defer->run(scheduler->context, defer); }
}
void vok_task_entry(void) {
    /* Entered by the first switch to a new task. */
    Vok_Scheduler *scheduler = starting;
#ifdef VOK_ASAN
    asan_finish_switch(scheduler, NULL);
#endif
    reap(scheduler);
    Vok_Task *self = scheduler->current;
    /* A task cancelled before it ran never starts: its box keeps the closure. */
    if (self->cancelled) self->fault = VOK_FAULT_CANCELLED;
    else {
        /* Tasks share the context: a task's fault frames end with it, since
         * join reports its fault as a value. */
        int64_t traced = scheduler->context->traced;
        self->started = 1; self->fault = self->run(scheduler->context, self->box);
        /* Its report goes to the joiner (Task.Fault.message), which decides where it is printed. */
        if (self->fault && self->fault != VOK_FAULT_CANCELLED) self->report = vok_fault_text(scheduler->context, self->fault);
        scheduler->context->traced = traced;
        /* The run released the closure; a result now owns the box start. */
        vok_heap_release_hold(&self->closure_hold);
        if (!self->fault && self->result_layout && scheduler->heap)
            vok_heap_hold(scheduler->heap, &self->result_hold, self->result_layout, self->box);
    }
    if (self->fault && self->cancelled && self->fault != VOK_FAULT_CANCELLED) self->fault = VOK_FAULT_CANCELLED;
    finish_children(scheduler, self);
    run_deferred(scheduler, self);
    /* Its frames are gone: its table and pin are free to be reclaimed. */
    live_set(NULL); vok_live_unpin(self->live_base); self->live_base = NULL;
    if (vok_profile_on) vok_profile_ended(profile_of(self), self->fault, self->report);
    const int taken = self->waiters || self->gathered_by || self->heard || !self->program;
    self->state = TASK_DONE; wake_waiters(self); if (scheduler->settling && self->program) vok_task_wake(&scheduler->root); if (self->gathered_by) react(scheduler, self);
    if (self->fault && self->fault != VOK_FAULT_CANCELLED && !taken) unheard_enter(scheduler, self);
    else if (self->handed && !self->unjoined && !taken) keep_ended(scheduler, self);
    atomic_fetch_sub_explicit(&scheduler->alive, 1, memory_order_relaxed);
    scheduler->zombie = self;
    if (self->unjoined && !self->unheard) {
        if (self->heard) { free(self->report); self->report = NULL; }
        else if (self->report) {
            /* A detached task cannot be joined: report its fault now instead of waiting for forget() at exit or a later spawn. */
            fflush(stdout); fputs(self->report, stderr); fflush(stderr);
            free(self->report); self->report = NULL;
        }
        retire(scheduler, self);
    }
    schedule(scheduler);
    abort(); /* a done task is never resumed */
}
int32_t vok_task_spawn(Vok_Context *context, Vok_TaskRun run, Vok_TaskDrop drop, uint64_t box_size,
                           const char *key, int64_t key_length,
                           const Vok_ValueLayout *result, const Vok_ValueLayout *closure, uint64_t closure_offset,
                           void **box, int64_t *id, const char *site) {
    const char *task_name = named; named = NULL;
    const int alone = unjoined; unjoined = 0; const int64_t form = next_form; next_form = 0;
    if (!vok_span_ok((uintptr_t)key, key_length)) return refuse(BAD_SPAN);
    Vok_Scheduler *scheduler = of(context);
    *box = NULL; *id = 0;
    if (!scheduler) return refuse(NO_TASKS);
    if (vok_task_cancelled(scheduler->current)) return VOK_FAULT_CANCELLED;
    free_retired(scheduler);
    if (scheduler->free_count == 0 && scheduler->next_id - 1 >= scheduler->capacity) {
        int64_t capacity = scheduler->capacity ? scheduler->capacity * 2 : TASK_TABLE_INITIAL_CAPACITY;
        Vok_Task **table = realloc(scheduler->table, (size_t)capacity * sizeof(*table));
        if (!table) return VOK_FAULT_MEMORY;
        memset(table + scheduler->capacity, 0, (size_t)(capacity - scheduler->capacity) * sizeof(*table));
        scheduler->table = table;
        uint32_t *generations = realloc(scheduler->generations, (size_t)capacity * sizeof(*generations));
        if (!generations) return VOK_FAULT_MEMORY;
        memset(generations + scheduler->capacity, 0, (size_t)(capacity - scheduler->capacity) * sizeof(*generations));
        scheduler->generations = generations; scheduler->capacity = capacity;
    }
    Vok_Task *task = calloc(1, sizeof(*task));
    if (!task) return VOK_FAULT_MEMORY;
    task->box = vok_buffer_allocate(context, box_size ? box_size : 1);
    /* Zeroed, as a thread's box is: a run that faults drops the partial
     * result at the box start (llvm task run), and a reused block held
     * another value there, whose buffers were dropped again (the db suite
     * crashed once records and boxes were freed at join). */
    if (task->box) memset(task->box, 0, box_size ? box_size : 1);
    /* Read once: a search of the environment for each task was a tenth of opening a WebSocket. */
    if (!scheduler->stack_size) scheduler->stack_size = stack_bytes();
    task->stack_size = scheduler->stack_size;
    int fresh = !(scheduler->spares && scheduler->spare_size == task->stack_size);
    if (!fresh && scheduler->cold >= scheduler->spares) scheduler->cold = scheduler->spares - 1;
    task->stack = !fresh ? scheduler->spare[--scheduler->spares] : stack_cut(scheduler, task->stack_size);
    if (scheduler->spares - scheduler->cold < scheduler->idle_low) scheduler->idle_low = scheduler->spares - scheduler->cold;
    if (!task->box || task->stack == MAP_FAILED) {
        if (task->box) vok_buffer_free(context, task->box);
        if (task->stack != MAP_FAILED) munmap(task->stack, task->stack_size);
        free(task); return VOK_FAULT_MEMORY;
    }
    /* The overflow guard: a page-table marker (Linux 6.13's guard regions),
     * which keeps neighbouring stacks one kernel mapping; mprotect where the
     * kernel has none, which splits the mapping, so there a process holds
     * about vm.max_map_count / 2 tasks (32,765 by default, bench/runtime/tasks). A
     * spawn that cannot make its guard fails rather than run without one. */
    if (fresh
#if defined(__linux__)
        && madvise(task->stack, (size_t)sysconf(_SC_PAGESIZE), VOK_MADV_GUARD_INSTALL) != 0
#endif
        && mprotect(task->stack, (size_t)sysconf(_SC_PAGESIZE), PROT_NONE) != 0) {
        vok_buffer_free(context, task->box); munmap(task->stack, task->stack_size); free(task); return VOK_FAULT_MEMORY;
    }
    /* Stacks lie at the same offset in a page, so the tops of many shared a few sets of the first cache, and a chain of 30 calls missed at each
     * switch: each stack starts a little lower than its neighbour. */
    prepare_stack(&task->sp, task->stack, task->stack_size - ((uintptr_t)task->stack / task->stack_size % STACK_SHIFTS) * STACK_SHIFT_BYTES);
    task->unjoined = alone || form == FORM_TIMERS; task->program = form != 0;
    task->scheduler = scheduler; task->run = run; task->drop = drop; task->box_size = box_size;
    task->live_generation = task->live_base = vok_live_pin(task_name != NULL); task->live_noted = 0;
    task->key = key; task->key_length = key_length; task->site = task_name ? task_name : site;
    /* A task spawned in a budget scope is part of the bounded call: it draws on the same grant (switch_to parks and
     * resumes the scope for it). Without it, a scope that took the whole budget left its own child 0 bytes (R011). */
    task->memory_scope = vok_memory_scope; if (vok_memory_scope) vok_memory_scope->spawned = 1;
    /* Inherit any active cooperative CPU deadline and a copy of the live step fuel (0: unlimited, >0: remaining, -1: exhausted)
     * so a child task is bounded too. */
    task->deadline_ms = scheduler->current->deadline_ms;
    task->fuel_remaining = scheduler->context->fuel_remaining;
    task->result_layout = result; task->closure_layout = closure; task->closure_offset = closure_offset;
    vok_value_code_retain(closure);
    if (closure && scheduler->heap)
        vok_heap_hold(scheduler->heap, &task->closure_hold, closure, (char *)task->box + closure_offset);
    task->slot = scheduler->free_count ? scheduler->free_slots[--scheduler->free_count] : scheduler->next_id++ - 1;
    task->id = task->slot + 1 + ((int64_t)scheduler->generations[task->slot] << VOK_HANDLE_GENERATION_SHIFT);
    scheduler->table[task->slot] = task;
    /* Its own stack's end plus the reserve (a quarter of a small stack). */
    size_t reserve = task->stack_size / 4 < VOK_STACK_RESERVE ? task->stack_size / 4 : VOK_STACK_RESERVE;
    task->stack_floor = (int64_t)(uintptr_t)task->stack + (int64_t)reserve;
    if (form == FORM_TIMERS) { task->memory_scope = NULL; task->deadline_ms = 0; task->fuel_remaining = 0; }
    Vok_Task *parent = form == FORM_TIMERS ? &scheduler->root : scheduler->current;
    task->parent = parent; task->sibling = parent->children; parent->children = task;
    if (task->sibling) task->sibling->previous_sibling = task;
    atomic_fetch_add_explicit(&scheduler->alive, 1, memory_order_relaxed); watch(scheduler);
    if (form == FORM_PROMISE) task->state = TASK_HELD; else enqueue(task);
    if (vok_profile_on) {
        vok_profile_task = profile_of(parent);
        /* It starts in its spawner's span: its work is part of the same request. */
        task->profile_id = vok_profile_id(); task->profile_span = vok_profile_span; vok_profile_spawned(task->profile_id, site);
    }
    *box = task->box; *id = task->id;
    return 0;
}
/* ID below 0 is the `await` of the task -ID (sdk/core/task.vok awaitPromise): when that has ended, the tasks that are ready run first, as
 * they do while a join waits. With nothing ready and no I/O that can make a task ready there is no other to let run. */
int32_t vok_task_join(Vok_Context *context, int64_t id, int64_t *fault) {
    Vok_Scheduler *scheduler = of(context); *fault = 0;
    if (!scheduler) return refuse(NO_TASKS);
    free_retired(scheduler);
    const int awaits = id < 0; if (awaits) id = -id;
    Vok_Task *task = lookup(scheduler, id);
    /* An awaited Promise that is over has no task when another await took it: what it left is in the Promise (sdk/core/task.vok taken). */
    if (awaits && (!task || task->state == TASK_DONE)
        && (scheduler->ready || vok_replay_mode != VOK_REPLAY_OFF || vok_services_io_pending(scheduler->services, 1))) {
        int32_t cut = vok_task_yield(context); if (cut) return cut;
        task = lookup(scheduler, id);
    }
    if (awaits && !task) return 0;
    if (!task || task == scheduler->current || task->shared) return refuse("Task.join: the task is not there (a join took it already), is shared, or is the task that joins");
    if (task->unheard && task->state == TASK_DONE) unheard_leave(scheduler, task);
    int32_t status = await_done(scheduler, task, 1);
    /* An await that is cancelled takes nothing: nobody will, unless another one waits. */
    if (status) { if (awaits) { task->heard = 1; if (!task->joiners) task->unjoined = 1; } return status; }
    /* Another joiner took it meanwhile: it is gone, as a second join finds. */
    if (task->slot < 0 && awaits) return 0;
    if (task->slot < 0) return refuse("Task.join: another join took the task while this one waited");
    /* A fault is its last use: Task.join takes only a value, and the report goes to this joiner. */
    *fault = task->fault;
    if (task->fault) { free(scheduler->joined); scheduler->joined = task->report; task->report = NULL; retire(scheduler, task); }
    /* A task over the budget fails alone (its joiner gets fault 11 as a
     * value), and the Refs it held are garbage now. Only a Ref allocation
     * collects by itself, and the joiner's next allocation may be a buffer,
     * so the budget is given back here: a join is a safepoint, every frame
     * is rooted. A refused collection (an open borrow) changes nothing. */
    if (*fault == VOK_FAULT_MEMORY && scheduler->heap) {
        uint64_t reclaimed = 0; (void)vok_heap_collect_if_used(scheduler->heap, context, &reclaimed);
    }
    return 0;
}
/* Task.contained: RUN (a task body with a mut parameter, compiler emitTaskBody) on this task's stack, with PLACE, the
 * caller's state, changed where it is and its fault held here. A fault leaves each frame by its exit, which releases
 * what the frame held, so the stack is clean when the status arrives. The handles, channels and cells made inside and
 * not given to the thread (Stream.last, Task.lasting) close, newest first, as at a task's end; those made before stay.
 * PLACE is as the fault left it. The report waits for vok_task_fault_report and the code for
 * vok_task_contained_fault. A cancelled task is not held: it ends. Tasks spawned inside stay the running task's
 * children. */
typedef int32_t (*Vok_PlacedRun)(Vok_Context *, void *box, void *place);
int32_t vok_task_contained(Vok_Context *context, Vok_PlacedRun run, void *box, void *place) {
    Vok_Scheduler *scheduler = of(context);
    if (!scheduler) return run(context, box, place);
    Vok_Task *self = scheduler->current;
    /* A mark of its own in the task's list: any other entry may leave the list inside RUN. */
    Vok_TaskDefer mark = {0}; vok_task_defer(context, &mark);
    int outermost = mark.task == &scheduler->root && !scheduler->root_mark;
    if (outermost) scheduler->root_mark = &mark;
    int64_t traced = context->traced; int shield = self->shield;
    int32_t status = run(context, box, place);
    /* A fault left its shields unended: the task goes on at the level it had. */
    if (status) self->shield = shield;
    scheduler->contained = 0;
    if (outermost) scheduler->root_mark = NULL;
    if (!status || status == VOK_FAULT_CANCELLED || vok_task_cancelled(self)) { vok_task_undefer(&mark); return status; }
    free(scheduler->joined); scheduler->joined = vok_fault_text(context, status);
    context->traced = traced;
    /* In a module's initializer the entries went to the thread's root, and the mark with them: nothing to close. */
    while (mark.task == self && self->deferred && self->deferred != &mark) {
        Vok_TaskDefer *defer = self->deferred; vok_task_undefer(defer); defer->run(context, defer);
    }
    vok_task_undefer(&mark);
    if (status == VOK_FAULT_TIMEOUT) {
        atomic_fetch_and_explicit((_Atomic int64_t *)&context->grants, ~((int64_t)VOK_GRANT_TIMEOUT), memory_order_relaxed);
    }
    scheduler->contained = status;
    return 0;
}
int64_t vok_task_contained_fault(int32_t *status, Vok_Context *context) {
    (void)status; Vok_Scheduler *scheduler = of(context);
    int32_t fault = scheduler ? scheduler->contained : 0;
    if (scheduler) scheduler->contained = 0;
    return fault;
}
/* Memory.budgeted: RUN (a task body, compiler/llvm.vok emitTaskBody) on this
 * task's stack with BYTES of the running budget; its result is in BOX. 0 when
 * it returned or when the scope refused it memory (its partial result is
 * dropped and zero, and vok_memory_scope_failed says so); else its fault. */
int32_t vok_memory_budgeted(Vok_Context *context, int64_t bytes, Vok_TaskRun run, void *box) {
    /* BYTES -1: Memory.region, a lifetime on the running budget. */
    if (bytes == -1) {
        Vok_Scheduler *scheduler = of(context); Vok_Heap *heap = scheduler ? scheduler->heap : NULL;
        vok_heap_region_enter(heap);
        int32_t status = run(context, box);
        vok_heap_region_leave(heap); return status;
    }
    Vok_MemoryScope scope;
    vok_memory_scope_enter((int64_t *)context, &scope, bytes);
    int32_t status = run(context, box);
    /* The scope ends with this call: a task spawned in it that still runs goes on in the enclosing scope. A scope that made
     * no task looks at none: a server bounds each request, beside thousands of waiting connections. */
    Vok_Scheduler *scheduler = scope.spawned ? of(context) : NULL;
    if (scheduler) {
        if (scope.parent) scope.parent->spawned = 1;
        for (int64_t slot = 0; slot < scheduler->next_id - 1; slot++) {
            Vok_Task *task = scheduler->table[slot];
            if (!task || task == scheduler->current) continue;
            if (task->memory_scope == &scope) { task->memory_scope = scope.parent; continue; }
            for (Vok_MemoryScope *link = task->memory_scope; link; link = link->parent)
                if (link->parent == &scope) { link->parent = scope.parent; break; }
        }
    }
    return vok_memory_scope_leave((int64_t *)context, &scope, status);
}
int32_t vok_task_take(Vok_Context *context, int64_t id, const char *key, int64_t key_length, void **box) {
    Vok_Scheduler *scheduler = of(context); *box = NULL;
    if (!vok_span_ok((uintptr_t)key, key_length)) return refuse(BAD_SPAN);
    if (scheduler) free_retired(scheduler);
    Vok_Task *task = scheduler ? lookup(scheduler, id) : NULL;
    if (!task || task->state != TASK_DONE || task->fault || task->taken) return refuse("Task.join: the task has no result to take: it has not ended, it faulted, or a join took it already");
    if (key_length != task->key_length || memcmp(key, task->key, (size_t)key_length)) return refuse("Task.join: the task's result is of another type than this join reads");
    task->taken = 1; vok_heap_release_hold(&task->result_hold); *box = task->box;
    retire(scheduler, task);
    return 0;
}
int32_t vok_task_cancel(Vok_Context *context, int64_t id, int64_t *accepted) {
    Vok_Scheduler *scheduler = of(context); *accepted = 0;
    Vok_Task *task = scheduler ? lookup(scheduler, id) : NULL;
    if (!task) return refuse("Task.cancel: the task is not there (it ended and a join took it)");
    if (task->state == TASK_DONE || task->cancelled) return 0;
    task->cancelled = 1; *accepted = 1;
    if (task->state == TASK_HELD) enqueue(task);
    else if (task->state == TASK_PARKED && !task->finishing && !task->shield) vok_task_wake(task);
    return 0;
}

typedef struct { Vok_Task *task; int fired; } Sleeper;
static void slept(void *user, Vok_IOResult result) {
    (void)result; Sleeper *sleep = user; sleep->fired = 1; vok_task_wake(sleep->task);
}
int32_t vok_task_sleep(Vok_Context *context, int64_t milliseconds) {
    Vok_Scheduler *scheduler = of(context);
    if (!scheduler) return refuse(NO_TASKS);
    if (vok_task_cancelled(scheduler->current)) return VOK_FAULT_CANCELLED;
    if (vok_replay_mode == VOK_REPLAY_REPLAY) {
        /* No timer: the recorded batch that woke it wakes it again, and the
         * loop below is the recorded one's, with that wake as "fired". */
        Vok_Task *self = scheduler->current; self->replay_woken = 0; int32_t status = 0;
        while (!self->replay_woken) {
            status = park_task(scheduler, 1);
            if (status == VOK_FAULT_CANCELLED && !self->replay_woken) while (!self->replay_woken) park_task(scheduler, 0);
            if (status) break;
        }
        return status;
    }
    Sleeper sleep = {scheduler->current, 0}; Vok_IOOp *operation = NULL;
    int32_t error = vok_services_timer(scheduler->world, milliseconds > 0 ? (uint64_t)milliseconds : 0, slept, &sleep, &operation);
    if (error) return refuse(NO_TIMER);
    int32_t status = 0;
    while (!sleep.fired) {
        if (vok_profile_on) { vok_profile_reason = PROFILE_FOR_SLEEP; vok_profile_resource = milliseconds; }
        status = park_task(scheduler, 1);
        if (status == VOK_FAULT_CANCELLED && !sleep.fired) {
            /* The timer callback still points at this frame: cancel it and
             * wait for its completion before unwinding. */
            vok_io_cancel(operation);
            while (!sleep.fired) park_task(scheduler, 0);
        }
        if (status) break;
    }
    return status;
}
/* Task.within: the fault of task ID once it ends (0 when it returned), as vok_task_join, after it is cancelled when
 * MILLISECONDS pass first. The deadline is a timer of the joiner, not a task: a request's deadline took two more tasks
 * and their stacks (app/app.vok planned). A cancelled task that does not wait again still runs to its end. */
int64_t vok_task_join_within(int32_t *status, Vok_Context *context, int64_t id, int64_t milliseconds) {
    Vok_Scheduler *scheduler = of(context);
    Vok_Task *task = scheduler ? lookup(scheduler, id) : NULL;
    if (!task || task == scheduler->current || task->shared) { *status = refuse("Task.join: the task is not there (a join took it already), is shared, or is the task that joins"); return 0; }
    if (task->state != TASK_DONE) {
        Vok_Task *self = scheduler->current;
        Sleeper sleep = {self, 0}; Vok_IOOp *timer = NULL;
        if (vok_services_timer(scheduler->world, milliseconds > 0 ? (uint64_t)milliseconds : 0, slept, &sleep, &timer)) {
            *status = refuse(NO_TIMER); return 0;
        }
        int32_t fault = 0;
        while (task->state != TASK_DONE && !sleep.fired && !fault) {
            self->next_waiter = task->waiters; task->waiters = self;
            if (task->unheard == 1) { unheard_leave(scheduler, task); enqueue_first(task); }
            if (vok_profile_on) { vok_profile_reason = PROFILE_FOR_JOIN; vok_profile_resource = (int64_t)profile_of(task); }
            task->joiners++; atomic_fetch_add_explicit(&scheduler->joining, 1, memory_order_relaxed);
            fault = park_task(scheduler, 1);
            atomic_fetch_sub_explicit(&scheduler->joining, 1, memory_order_relaxed); task->joiners--;
            /* Woken by the timer or a cancel, not by its end (wake_waiters empties the list): leave the list. */
            if (task->state != TASK_DONE) unwait(task, self);
        }
        if (!sleep.fired) { vok_io_cancel(timer); while (!sleep.fired) park_task(scheduler, 0); }
        else if (task->state != TASK_DONE) { int64_t accepted = 0; (void)vok_task_cancel(context, id, &accepted); }
        if (fault) { *status = fault; return 0; }
    }
    int64_t fault = 0; int32_t error = vok_task_join(context, id, &fault);
    if (error) *status = error;
    return fault;
}
static int64_t finish_shared_wait(Vok_Scheduler *scheduler, Vok_Context *context, Vok_Task *task) {
    if (task->unheard && task->state == TASK_DONE) unheard_leave(scheduler, task);
    if (task->fault == VOK_FAULT_MEMORY && scheduler->heap) {
        uint64_t reclaimed = 0; (void)vok_heap_collect_if_used(scheduler->heap, context, &reclaimed);
    }
    return task->fault;
}
/* Attach a Task.shared Promise cell to task ID: refuses if missing, already shared, taken, or unjoined. */
int64_t vok_task_share(int32_t *status, Vok_Context *context, int64_t id) {
    Vok_Scheduler *scheduler = of(context);
    Vok_Task *task = scheduler ? lookup(scheduler, id) : NULL;
    if (!task || task->shared || task->taken || task->unjoined) {
        *status = refuse("Task.shared: the promise is not there or is already shared");
        return 0;
    }
    task->shared = 1;
    return 0;
}
/* Wait for a shared Promise's task without retiring it or touching scheduler->joined.
 * Returns -1 if another waiter already retired it, 0 on normal completion, or the fault code (> 0).
 * ID 0 with AWAITS != 0 performs only the JS await microtask turn for an already-cached shared Promise. */
int64_t vok_task_wait_shared(int32_t *status, Vok_Context *context, int64_t id, int64_t awaits) {
    Vok_Scheduler *scheduler = of(context);
    if (!scheduler) { *status = refuse(NO_TASKS); return 0; }
    free_retired(scheduler);
    if (id == 0) {
        if (awaits && (scheduler->ready || vok_replay_mode != VOK_REPLAY_OFF || vok_services_io_pending(scheduler->services, 1))) {
            int32_t cut = vok_task_yield(context); if (cut) *status = cut;
        }
        return 0;
    }
    Vok_Task *task = lookup(scheduler, id);
    if (awaits && (!task || task->state == TASK_DONE)
        && (scheduler->ready || vok_replay_mode != VOK_REPLAY_OFF || vok_services_io_pending(scheduler->services, 1))) {
        int32_t cut = vok_task_yield(context); if (cut) { *status = cut; return 0; }
        task = lookup(scheduler, id);
    }
    if (!task) return -1;
    if (task == scheduler->current) { *status = refuse("Task.join: cannot join the running task"); return 0; }
    if (task->state != TASK_DONE) {
        int32_t wait_status = await_done(scheduler, task, 1);
        if (wait_status) { if (awaits) task->heard = 1; *status = wait_status; return 0; }
        if (task->slot < 0) return -1;
    }
    return finish_shared_wait(scheduler, context, task);
}
/* Wait for a shared Promise's task with a deadline, cancelling it if MILLISECONDS pass first, without retiring it. */
int64_t vok_task_wait_shared_within(int32_t *status, Vok_Context *context, int64_t id, int64_t milliseconds) {
    Vok_Scheduler *scheduler = of(context);
    if (!scheduler) { *status = refuse(NO_TASKS); return 0; }
    free_retired(scheduler);
    Vok_Task *task = lookup(scheduler, id);
    if (!task) return -1;
    if (task == scheduler->current) { *status = refuse("Task.join: cannot join the running task"); return 0; }
    if (task->state != TASK_DONE) {
        Vok_Task *self = scheduler->current;
        Sleeper sleep = {self, 0}; Vok_IOOp *timer = NULL;
        if (vok_services_timer(scheduler->world, milliseconds > 0 ? (uint64_t)milliseconds : 0, slept, &sleep, &timer)) {
            *status = refuse(NO_TIMER); return 0;
        }
        int32_t fault = 0; int done = 0;
        while (!done && !sleep.fired && !fault) {
            self->next_waiter = task->waiters; task->waiters = self;
            if (task->unheard == 1) { unheard_leave(scheduler, task); enqueue_first(task); }
            if (vok_profile_on) { vok_profile_reason = PROFILE_FOR_JOIN; vok_profile_resource = (int64_t)profile_of(task); }
            task->joiners++; atomic_fetch_add_explicit(&scheduler->joining, 1, memory_order_relaxed);
            fault = park_task(scheduler, 1);
            done = task->state == TASK_DONE;
            if (!done) unwait(task, self);
            atomic_fetch_sub_explicit(&scheduler->joining, 1, memory_order_relaxed); task->joiners--;
        }
        if (!sleep.fired) { vok_io_cancel(timer); while (!sleep.fired) park_task(scheduler, 0); }
        else if (!done) {
            Vok_Task *live = lookup(scheduler, id);
            if (live && live->state != TASK_DONE) { int64_t accepted = 0; (void)vok_task_cancel(context, id, &accepted); }
        }
        if (fault) { *status = fault; return 0; }
        task = lookup(scheduler, id);
        if (!task) return -1;
        if (task->state != TASK_DONE) {
            int32_t wait_status = await_done(scheduler, task, 1);
            if (wait_status) { *status = wait_status; return 0; }
            if (task->slot < 0) return -1;
        }
    }
    return finish_shared_wait(scheduler, context, task);
}
/* Retire a finished shared task after its outcome has been published into _kept (idempotent). */
int64_t vok_task_retire_shared(int32_t *status, Vok_Context *context, int64_t id) {
    (void)status; Vok_Scheduler *scheduler = of(context);
    if (!scheduler) return 0;
    Vok_Task *task = lookup(scheduler, id);
    if (task && task->shared && task->state == TASK_DONE) {
        if (task->unheard) unheard_leave(scheduler, task);
        free(task->report); task->report = NULL;
        retire(scheduler, task);
    }
    free_retired(scheduler);
    return 0;
}
/* Propagate a joined task's Fault as an R004 runtime fault carrying TEXT (never caught as a typed E rejection). */
int64_t vok_task_fail(int32_t *status, Vok_Context *context, const char *text, int64_t text_length) {
    (void)context;
    if (!vok_span_ok((uintptr_t)text, text_length)) { *status = refuse(BAD_SPAN); return 0; }
    vok_fault_reason(VOK_FAULT_ASSERTION, (int64_t)(intptr_t)text, text_length);
    *status = VOK_FAULT_ASSERTION;
    return 0;
}
/* Task.shield and its dispose: DELTA (1 or -1) on the running task's shield; the level after. A cancel that came while
 * it was above 0 takes effect at the task's next wait. */
int64_t vok_task_shield(int32_t *status, Vok_Context *context, int64_t delta) {
    Vok_Scheduler *scheduler = of(context);
    if (!scheduler) { *status = refuse(NO_TASKS); return 0; }
    Vok_Task *self = scheduler->current;
    self->shield += (int)delta;
    if (self->shield < 0) self->shield = 0;
    return self->shield;
}
/* Task.bounded deadline control: positive MS enters a cooperative deadline scope (returning the previous deadline,
 * >= 0); non-positive MS restores the previous deadline (-MS) and clears any timeout flag. */
int64_t vok_task_deadline(int32_t *status, Vok_Context *context, int64_t milliseconds) {
    Vok_Scheduler *scheduler = of(context);
    if (!scheduler) { *status = refuse(NO_TASKS); return 0; }
    Vok_Task *self = scheduler->current;
    if (milliseconds > 0) {
        watch(scheduler);
        int64_t prev = self->deadline_ms;
        int64_t now = vok_clock_ms();
        int64_t target = milliseconds > INT64_MAX - now ? INT64_MAX : now + milliseconds;
        if (prev > 0 && prev < target) target = prev;
        self->deadline_ms = target; self->deadlines++;
        if (now < target) {
            atomic_fetch_and_explicit((_Atomic int64_t *)&context->grants, ~((int64_t)VOK_GRANT_TIMEOUT), memory_order_relaxed);
        }
        atomic_store_explicit(&scheduler->deadline_ms, target, memory_order_release);
        int64_t before = atomic_fetch_add_explicit(&deadlines_active, 1, memory_order_acq_rel);
        if (before == 0) {
            pthread_mutex_lock(&watch_lock);
            pthread_cond_signal(&watch_cond);
            pthread_mutex_unlock(&watch_lock);
        }
        return prev;
    }
    int64_t prev = -milliseconds;
    self->deadline_ms = prev;
    atomic_store_explicit(&scheduler->deadline_ms, prev, memory_order_release);
    if (prev > 0 && vok_clock_ms() >= prev) {
        atomic_fetch_or_explicit((_Atomic int64_t *)&context->grants, VOK_GRANT_TIMEOUT, memory_order_relaxed);
    } else {
        atomic_fetch_and_explicit((_Atomic int64_t *)&context->grants, ~((int64_t)VOK_GRANT_TIMEOUT), memory_order_relaxed);
    }
    if (self->deadlines > 0) { self->deadlines--; atomic_fetch_sub_explicit(&deadlines_active, 1, memory_order_acq_rel); }
    return 0;
}
/* Deterministic per-task cooperative loop fuel (context word 72, byte offset 576):
 * 0 means unlimited, > 0 means remaining ticks, -1 means exhausted (VOK_GRANT_FUEL stays set).
 * ticks > 0 sets the active fuel (clamped to any tighter active budget, keeping -1 exhausted) and returns the previous value;
 * ticks == 0 clears fuel to unlimited (0) and returns the previous value;
 * ticks == -1 marks fuel exhausted (-1, VOK_GRANT_FUEL set) and returns the previous value;
 * ticks < -1 restores fuel to -(ticks + 1) (> 0) and returns the previous value. */
int64_t vok_task_fuel(int32_t *status, Vok_Context *context, int64_t ticks) {
    (void)status;
    if (!context) return 0;
    int64_t prev = context->fuel_remaining;
    if (ticks > 0) {
        int64_t next = prev < 0 ? -1 : (prev > 0 && prev < ticks) ? prev : ticks;
        set_fuel(context, next);
        return prev;
    }
    int64_t next = ticks == 0 ? 0 : (ticks == -1 ? -1 : -(ticks + 1));
    set_fuel(context, next);
    Vok_Scheduler *scheduler = of(context);
    if (!scheduler || scheduler->current->deadline_ms == 0 || vok_clock_ms() < scheduler->current->deadline_ms) {
        atomic_fetch_and_explicit((_Atomic int64_t *)&context->grants, ~((int64_t)VOK_GRANT_TIMEOUT), memory_order_relaxed);
    }
    return prev;
}
/* Task.turn: changes each time a task of this thread leaves the CPU (a wait, a yield, a switch). Until it changes, the
 * running task has received nothing, so what it read of the world before still stands for it (sqlite Database.version). */
int64_t vok_task_turn(int32_t *status, Vok_Context *context) {
    Vok_Scheduler *scheduler = of(context);
    if (!scheduler) { *status = refuse(NO_TASKS); return 0; }
    return scheduler->turns;
}
/* Nanoseconds on the monotonic clock, not replayed: JavaScript's performance.now and process.hrtime (sdk/core/task.vok nanos). */
int64_t vok_task_nanos(int32_t *status, Vok_Context *context) {
    (void)status; (void)context; vok_inputs_unseen("clock"); return vok_clock_ns();
}
/* Whether Task.now has passed AT, for a parallel body (sdk/core/task.vok past). */
bool vok_task_past(int32_t *status, Vok_Context *context, int64_t at) {
    (void)status; (void)context; return vok_clock_ns() / 1000000 > at;
}
int32_t vok_task_now(Vok_Context *context, int64_t *milliseconds) {
    vok_inputs_unseen("clock"); *milliseconds = vok_replay_clock(context, vok_clock_ns() / 1000000); return 0;
}

void vok_scheduler_exits(Vok_Context *context) { Vok_Scheduler *scheduler = of(context); if (scheduler) scheduler->exits = 1; }
/* main has returned. The program goes on while an async call of a .ts file or a timer does, and ends when none can go on (EXITS; a test ends
 * with its body). The fault of a failure that nobody took, or 0. */
int32_t vok_scheduler_settle(Vok_Context *context) {
    Vok_Scheduler *scheduler = of(context); if (!scheduler) return 0;
    Vok_Task *root = &scheduler->root; int stuck = 0; scheduler->settling = 1;
    while (scheduler->exits && !stuck) {
        Vok_Task *child = root->children; while (child && (!child->program || child->state == TASK_DONE || child->state == TASK_HELD)) child = child->sibling;
        if (!child) break;
        /* Not in the list of its waiters: a failure of the call is lost here as before. The end of any task of the program wakes the root. */
        stuck = park_task(scheduler, 0) != 0;
    }
    scheduler->settling = 0;
    while (scheduler->unheard) { lose(scheduler); if (scheduler->ready) { int32_t ignored = vok_task_yield(context); (void)ignored; } }
    return scheduler->lost ? vok_fault_because(VOK_FAULT_ASSERTION, scheduler->lost) : 0;
}
int32_t vok_scheduler_finish(Vok_Context *context) {
    Vok_Scheduler *scheduler = of(context);
    if (!scheduler) return 0;
    finish_children(scheduler, &scheduler->root);
    run_deferred(scheduler, &scheduler->root);
    forget_children(scheduler, &scheduler->root);
    free_retired(scheduler);
    reap(scheduler);
    return 0;
}
static int by_address(const void *a, const void *b) {
    uintptr_t x = (uintptr_t)*(void *const *)a, y = (uintptr_t)*(void *const *)b;
    return x < y ? -1 : x > y;
}
/* The kept stacks, unmapped as runs of neighbours: a million of them one
 * munmap each took 2.3 s (bench/runtime/tasks). */
static void unmap_spares(Vok_Scheduler *scheduler) {
    if (scheduler->spares > 0) qsort(scheduler->spare, (size_t)scheduler->spares, sizeof(void *), by_address);
    for (int64_t i = 0; i < scheduler->spares;) {
        char *start = scheduler->spare[i]; size_t length = scheduler->spare_size; i++;
        while (i < scheduler->spares && (char *)scheduler->spare[i] == start + length) { length += scheduler->spare_size; i++; }
        munmap(start, length);
    }
    scheduler->spares = 0; scheduler->cold = 0;
}
void vok_scheduler_destroy(Vok_Scheduler *scheduler) {
    if (here == scheduler) here = NULL;
    if (!scheduler) return;
    unwatch(scheduler);
    unmap_spares(scheduler);
    if (scheduler->arena_left) munmap(scheduler->arena, (size_t)scheduler->arena_left * scheduler->arena_size);
    free(scheduler->spare);
    free(scheduler->joined); free(scheduler->kept); free(scheduler->lost);
    free(scheduler->table); free(scheduler->generations); free(scheduler->free_slots); free(scheduler);
}

/* Task.thread (task.h). A record belongs to the World that spawned it, in its
 * spawning task's deferred work; the OS thread touches only run, box and
 * fault, and signals once when it is done, after which the record is the
 * spawner's alone. Ids come from one process counter, so another World's id
 * is never found here. */
typedef struct Thread {
    Vok_TaskDefer defer;   /* first: the defer is the thread */
    int64_t id;
    Vok_ThreadRun run; Vok_TaskDrop drop; void *box;
    void *live_generation;
    const Vok_ValueLayout *code_layout;
    const Vok_ValueLayout *result_layout;
    const char *key; int64_t key_length;
    const char *site;          /* where its closure is (vok_task_spawn's SITE) */
    int32_t fault; int ran, ended, taken, charged, retired, joiners;
    char *report;              /* its fault's report (vok_fault_text), until a join takes it or its spawner ends */
    _Atomic int finished;      /* released by the OS thread after fault, held, ran and the box */
    _Atomic int vital, faulted; /* Thread.vital: a fault of it ends the process (vital_end), from whichever side sees both */
    int64_t held;              /* net bytes it left allocated (its result, values it sent), charged to the spawner */
    /* Cancel: the thread opens CANCEL_SIGNAL in its World and closes it at its
     * end; the spawner fires it at most once (cancel_sent), all under
     * cancels_lock. leaving, cancel_done and world are the thread's alone. */
    Vok_IOOp *cancel_signal; int cancel_wanted, cancel_sent, cancel_done, leaving;
    Vok_Scheduler *world;
    Vok_IOOp *signal;
    struct ThreadWait *waiters;
    uint64_t profile_id, profile_span;  /* its root task's id in the profile, and the span it starts in */
    struct Thread *next;
} Thread;
typedef struct ThreadWait { Vok_Task *task; struct ThreadWait *next; } ThreadWait;
static VOK_TLS Thread *threads;
static _Atomic int64_t thread_ids;

/* Cancelling a running thread (its spawner's end, as for child tasks): the
 * thread's root task gets fault 12 at its next suspension point. */
static pthread_mutex_t cancels_lock = PTHREAD_MUTEX_INITIALIZER;
static void cancel_arrived(void *user, Vok_IOResult result) {   /* on the thread */
    (void)result; Thread *thread = user; thread->cancel_done = 1;
    if (thread->leaving) return;   /* closed by the thread itself, at its end */
    Vok_Task *root = &thread->world->root;
    root->cancelled = 1;
    if (root->state == TASK_PARKED && !root->finishing) vok_task_wake(root);
}
static int32_t thread_hook(void *user, Vok_Context *context, int phase) {   /* on the thread */
    Thread *thread = user; Vok_Scheduler *scheduler = of(context);
    if (phase == VOK_THREAD_RESULT) {
        int32_t status = thread->result_layout?vok_value_transfer(thread->result_layout, thread->box):0;
        if (status == VOK_FAULT_TASK) unsent("the result of the thread", thread->site);
        if (status) thread->drop(context, thread->box, VOK_TASK_DROP_RESULT);
        return status;
    }
    pthread_mutex_lock(&cancels_lock);
    if (phase == VOK_THREAD_ENTER) {
        live_set(thread->live_generation);
        thread->world = scheduler;
        scheduler->root.site = thread->site;   /* the thread's root runs its closure */
        scheduler->root.profile_id = thread->profile_id; scheduler->root.profile_span = thread->profile_span;
        if (vok_profile_on) profile_run(&scheduler->root);
        if (thread->cancel_wanted) scheduler->root.cancelled = 1;
        /* A standing signal: the thread's own deadlocks are still fault 13. */
        else if (vok_services_signal_open(scheduler->world, 1, cancel_arrived, thread, &thread->cancel_signal)) thread->cancel_signal = NULL;
        pthread_mutex_unlock(&cancels_lock); return 0;
    }
    thread->leaving = 1; live_set(NULL);   /* this OS thread runs no more of its code */
    Vok_IOOp *signal = thread->cancel_signal; thread->cancel_signal = NULL;
    if (signal && !thread->cancel_sent) vok_io_signal(signal);
    thread->cancel_sent = 1;
    pthread_mutex_unlock(&cancels_lock);
    while (signal && !thread->cancel_done) vok_services_run(scheduler->services, 1);
    return 0;
}
static void cancel_thread(Thread *thread) {   /* on the spawner */
    pthread_mutex_lock(&cancels_lock);
    thread->cancel_wanted = 1;
    if (thread->cancel_signal && !thread->cancel_sent) { thread->cancel_sent = 1; vok_io_signal(thread->cancel_signal); }
    pthread_mutex_unlock(&cancels_lock);
}
/* The end of a vital thread that faulted: its report and the process's end, as a fault of main. */
static pthread_mutex_t vital_lock = PTHREAD_MUTEX_INITIALIZER;
static void vital_end(Thread *thread) {
    pthread_mutex_lock(&vital_lock);
    fflush(stdout); if (thread->report) fputs(thread->report, stderr);
    printf("runtime R%03d\n", thread->fault); fflush(NULL); _Exit(1);
}
/* The thread's fault, 0 when its work returned. */
static int32_t run_thread(Thread *thread) {
    int32_t fault = thread->fault = vok_process_thread(thread->run, thread->box, &thread->held, &thread->ran, &thread->report, thread_hook, thread);
    /* The thread says it faulted, then reads vital; vok_thread_vital says vital, then reads faulted: one of them sees both. */
    if (fault && fault != VOK_FAULT_CANCELLED) { atomic_store(&thread->faulted, 1); if (atomic_load(&thread->vital)) vital_end(thread); }
    if (vok_profile_on && thread->profile_id) {
        vok_profile_task = thread->profile_id; vok_profile_stop(PROFILE_RAN_DONE); vok_profile_ended(thread->profile_id, fault, thread->report);
    }
    Vok_IOOp *signal = thread->signal;   /* read first: after the store the record is the spawner's */
    atomic_store_explicit(&thread->finished, 1, memory_order_release);
    vok_io_signal(signal);
    /* A pool thread runs other work next: none of it is this thread's root task. */
    vok_profile_task = 0; vok_profile_span = 0;
    return fault;
}
/* A pool thread (parallel.c vok_pool_run) runs the work. Work that faulted skipped its own cleanup, and the kernel
 * releases what an OS thread issued only when that thread exits: its io_uring commands (a ublk queue's FETCH_REQ holds
 * the device until then). So such a thread exits; one whose work returned goes back to the pool. */
static int thread_job(void *thread) { return run_thread(thread) != 0; }
static int start_thread(Thread *thread) { return vok_pool_run(thread_job, thread); }
static void thread_ended(void *user, Vok_IOResult result) {
    (void)result; Thread *thread = user;
    /* What the thread wrote is visible from here (not by way of libuv's wakeup). */
    (void)atomic_load_explicit(&thread->finished, memory_order_acquire);   /* 1: stored before the signal */
    thread->signal = NULL; thread->ended = 1;
    for (ThreadWait *wait = thread->waiters; wait; wait = wait->next) vok_task_wake(wait->task);
}
static Thread *find_thread(int64_t id) {
    for (Thread *thread = threads; thread; thread = thread->next) if (thread->id == id) return thread;
    return NULL;
}
/* 0 once the thread ended; cancellable (a join), fault 12 when the waiting
 * task is cancelled first: its end then cancels and awaits the thread. */
static int32_t await_thread(Vok_Scheduler *scheduler, Thread *thread, int cancellable) {
    ThreadWait wait = {scheduler->current, thread->waiters};
    thread->waiters = &wait;
    int32_t status = 0;
    while (!thread->ended && !thread->retired) {
        if (vok_profile_on) { vok_profile_reason = PROFILE_FOR_THREAD; vok_profile_resource = (int64_t)thread->profile_id; }
        status = park_task(scheduler, cancellable);
        if (status == VOK_FAULT_CANCELLED) break;
    }
    ThreadWait **link = &thread->waiters;
    while (*link && *link != &wait) link = &(*link)->next;
    if (*link) *link = wait.next;
    if (status == VOK_FAULT_CANCELLED) return status;
    /* Its result's buffers are the spawner's now (freed or dropped here). */
    if (!thread->charged) { thread->charged = 1; scheduler->context->memory_remaining -= thread->held; }
    return 0;
}
/* Drop a result nobody took (one that never ran still owns its closure) and free the record. */
static void forget_thread(Vok_Context *context, Thread *thread) {
    /* A fault nobody joined is printed here, as main's is. */
    if (thread->report) { fflush(stdout); fputs(thread->report, stderr); fflush(stderr); free(thread->report); thread->report = NULL; }
    if (!thread->taken) thread->drop(context, thread->box, thread->ran == 2 ? VOK_TASK_DROP_RESULT : thread->ran == 1 ? VOK_TASK_DROP_EMPTY : VOK_TASK_DROP_CLOSURE);
    for (Thread **link = &threads; *link; link = &(*link)->next) if (*link == thread) { *link = thread->next; break; }
    vok_value_code_release(thread->code_layout);
    vok_live_unpin(thread->live_generation); free(thread->box); free(thread);
}
/* A thread that a join took or whose spawner ended no longer belongs to its spawner's end. Keep its box until the next
 * task call, as for Task.take, and its record while a task waits for it. */
static void retire_thread(Vok_Scheduler *scheduler,Thread *thread) {
    if(thread->retired)return;
    thread->retired=1;vok_task_undefer(&thread->defer);
    for(Thread **link=&threads;*link;link=&(*link)->next)if(*link==thread){*link=thread->next;break;}
    thread->next=scheduler->retired_threads;scheduler->retired_threads=thread;
}
static void free_retired_threads(Vok_Scheduler *scheduler) {
    Thread *thread=scheduler->retired_threads;scheduler->retired_threads=NULL;
    while(thread){
        Thread *next=thread->next;
        if(thread->joiners){thread->next=scheduler->retired_threads;scheduler->retired_threads=thread;}
        else forget_thread(scheduler->context,thread);
        thread=next;
    }
}
/* The spawning task's end: cancel the thread if it still runs and wait for it. The wait counts as a joiner, for a join
 * by another task may retire the thread meanwhile. */
static void thread_at_end(Vok_Context *context, Vok_TaskDefer *defer) {
    Thread *thread = (Thread *)defer; Vok_Scheduler *scheduler = of(context);
    if (!thread->ended) cancel_thread(thread);
    thread->joiners++; await_thread(scheduler, thread, 0); thread->joiners--;
    if (thread->retired) return;
    if (thread->joiners) retire_thread(scheduler, thread); else forget_thread(context, thread);
}
int32_t vok_thread_spawn(Vok_Context *context, Vok_ThreadRun run, Vok_TaskDrop drop, uint64_t box_size,
                             const Vok_ValueLayout *result, const Vok_ValueLayout *closure_layout,
                             const char *key, int64_t key_length, const void *closure, uint64_t closure_size,
                             uint64_t closure_offset, int64_t *id, const char *site) {
    if (!vok_span_ok((uintptr_t)key, key_length)) return refuse(BAD_SPAN);
    Vok_Scheduler *scheduler = of(context); *id = 0;
    if (!scheduler) return refuse(NO_TASKS);
    if (vok_task_cancelled(scheduler->current)) return VOK_FAULT_CANCELLED;
    free_retired(scheduler);
    int32_t transferred = closure_layout?vok_value_transfer(closure_layout, closure):0;
    if (transferred) return transferred == VOK_FAULT_TASK ? unsent("what the closure given to Task.thread captures:", site) : transferred;
    Thread *thread = calloc(1, sizeof(*thread));
    void *box = calloc(1, box_size ? box_size : 1);
    if (!thread || !box) { free(thread); free(box); return VOK_FAULT_MEMORY; }
    if (closure_size) memcpy((char *)box + closure_offset, closure, closure_size);
    thread->run = run; thread->drop = drop; thread->box = box; thread->key = key; thread->key_length = key_length; thread->result_layout = result; thread->site = site;
    thread->live_generation = vok_live_pin(0);
    if (vok_services_signal_open(scheduler->world, 0, thread_ended, thread, &thread->signal)) {
        vok_live_unpin(thread->live_generation); free(box); free(thread); return VOK_FAULT_MEMORY;   /* the caller drops its closure */
    }
    thread->code_layout = closure_layout; vok_value_code_retain(closure_layout);
    thread->id = atomic_fetch_add(&thread_ids, 1) + 1;
    if (vok_profile_on) {
        vok_profile_task = profile_of(scheduler->current);
        thread->profile_id = vok_profile_id(); thread->profile_span = vok_profile_span; vok_profile_spawned(thread->profile_id, site);
    }
    thread->next = threads; threads = thread;
    thread->defer.run = thread_at_end; vok_task_defer(context, &thread->defer);
    if (!start_thread(thread)) {
        /* No OS thread: it ends at once, never having run. */
        thread->fault = VOK_FAULT_MEMORY; atomic_store_explicit(&thread->finished, 1, memory_order_release); vok_io_signal(thread->signal);
    }
    *id = thread->id; return 0;
}
/* Thread.vital: a fault of thread ID ends the process at once with its report. Nothing joins a vital thread. */
int64_t vok_thread_vital(int32_t *status, Vok_Context *context, int64_t id) {
    Vok_Scheduler *scheduler = of(context);
    Thread *thread = scheduler ? find_thread(id) : NULL;
    if (!thread) { *status = refuse("Thread.vital: the thread is not there (a join took it already)"); return 0; }
    if (thread->joiners) { *status = refuse("Thread.vital: a task joins the thread already"); return 0; }
    atomic_store(&thread->vital, 1);
    if (atomic_load(&thread->faulted)) vital_end(thread);
    return 0;
}
int32_t vok_thread_join(Vok_Context *context, int64_t id, int64_t *fault) {
    Vok_Scheduler *scheduler = of(context); *fault = 0;
    if(scheduler)free_retired(scheduler);
    Thread *thread = scheduler ? find_thread(id) : NULL;
    if (!thread) return refuse("Thread.join: the thread is not there (a join took it already)");
    if (atomic_load(&thread->vital)) return refuse("Thread.join: the thread is vital: its fault ends the process, and nothing joins it");
    thread->joiners++;
    int32_t status = await_thread(scheduler, thread, 1);
    thread->joiners--;
    if (status) return status;
    if (thread->retired) return refuse("Thread.join: another join took the thread, or the task that started it ended, while this one waited");
    *fault = thread->fault;
    if (thread->fault) {
        free(scheduler->joined); scheduler->joined = thread->report; thread->report = NULL;
        retire_thread(scheduler,thread);
    }
    return 0;
}
int32_t vok_thread_take(Vok_Context *context, int64_t id, const char *key, int64_t key_length, void **box) {
    Vok_Scheduler *scheduler = of(context); *box = NULL;
    if (!vok_span_ok((uintptr_t)key, key_length)) return refuse(BAD_SPAN);
    if(scheduler)free_retired(scheduler);
    Thread *thread = scheduler ? find_thread(id) : NULL;
    if (!thread || !thread->ended || thread->fault || thread->taken) return refuse("Thread.join: the thread has no result to take: it has not ended, it faulted, or a join took it already");
    if (key_length != thread->key_length || (key_length && memcmp(key, thread->key, (size_t)key_length))) return refuse("Thread.join: the thread's result is of another type than this join reads");
    thread->taken = 1; *box = thread->box; retire_thread(scheduler,thread); return 0;
}

/* Channels: bounded FIFO queues of one value type between tasks. A value is
 * moved in by send and out by take; the channel's drop releases values still
 * queued when it closes for good. A channel belongs to the task that created
 * it and is closed when that task ends (after its children).
 *
 * A crossing channel (Task.crossing) also connects threads: the tasks of any
 * thread may use it while it lives. It is in the process's table (thread tag
 * 0 in its id), its state is under its lock, a value is marked shared on the
 * sending thread, and a waiting task waits on a loop signal of its own that
 * the waker sends from whichever thread it runs on: a wait on it is pending
 * I/O, never a deadlock (fault 13). A struct is never freed, only reused
 * with a new generation (released slots form a free list), so a stale id
 * never reaches the newer channel (stale). */
typedef struct Waiter {
    Vok_Task *task; struct Waiter *next;
    Vok_IOOp *signal; int listed, fired;   /* crossing channels */
    int receiving, handed;                     /* local channels: a receiver, and a value reserved for it */
    void *into; int delivered;                 /* vok_channel_exchange: where a sender may copy its value, and that it did */
} Waiter;
typedef struct Channel {
    Vok_TaskDefer defer;  /* first: the defer is the channel */
    uint32_t generation, index, open, live, crossing;
    const char *key; int64_t key_length;
    uint64_t size, capacity, head, count;
    uint64_t reserved;        /* queued values a wait reported ready, for its take */
    unsigned char *items;
    Vok_ChannelDrop drop;
    Vok_ChannelMark mark; /* crossing: marks a value shared before it is queued */
    Vok_HeapHold *holds; /* one per slot, when values hold Refs */
    const Vok_ValueLayout *managed;
    Vok_Scheduler *owner_scheduler; /* immutable after create: prevents cross-thread TaskDefer list corruption */
    Waiter *waiters, *waiters_tail;
    pthread_mutex_t lock;     /* crossing */
    struct Channel *free;     /* the next released slot of its table (new_channel) */
    uint64_t closed_ends;     /* bit g % 64: generation g was released at close (release_closed), not at its task's end */
    uint64_t version;         /* values sent so far: a cell's stores (Task.Cell.version, vok_cell_wait) */
    Vok_IOOp *watch;      /* a Ready set's notice (vok_channel_watch), signalled at the next change */
} Channel;
/* Per thread, as each thread runs its own World (Task.thread). */
static VOK_TLS Channel **channels;
static VOK_TLS uint32_t channel_count, channel_capacity;
static VOK_TLS Channel *channels_free;
/* The process's crossing channels, in chunks that never move: a lookup reads its chunk and slot with acquire loads
 * and no lock. Each Task.Cell load or store of every thread took one process lock to read this table, and eight
 * forwarding loops reading cold columns (ColdHome.cached) waited on it for a third of their time. A slot is
 * written once, under crossings_lock, and its Channel is never freed (a released one is reused). */
enum { CROSSING_CHUNK_BITS = 10, CROSSING_CHUNK = 1u << CROSSING_CHUNK_BITS };
static _Atomic(_Atomic(Channel *) *) crossings[(VOK_HANDLE_INDEX_MASK >> CROSSING_CHUNK_BITS) + 1];
static Channel *crossings_free;
static uint32_t crossing_count;
static pthread_mutex_t crossings_lock = PTHREAD_MUTEX_INITIALIZER;

static void unlock_channel(Channel *channel) { if (channel->crossing) pthread_mutex_unlock(&channel->lock); }
/* vok_thread_tag, set when the thread first creates a channel: a local
 * id is valid only on a thread that did, so lookups read it with no call
 * (three channel calls a value; 0 matches no local id). */
static VOK_TLS uint32_t own_tag;

/* KEY is the text of the value's type, which a unit holds once: the same pointer is the same type. Another unit's copy
 * is compared whole (a reply type's text was 3% of a VokApp page's CPU, memcmp at each channel call). */
static int matches(Channel *channel, const char *key, int64_t key_length) {
    return !key || key == channel->key
        || (key_length == channel->key_length && (key_length == 0 || !memcmp(key, channel->key, (size_t)key_length)));
}
/* What an id of a channel released at close finds: a closed, empty channel. Its slot may serve a newer channel
 * by now, so the id stays closed however long it is kept, and the table needs no rule for which ids are still
 * reachable. An id of a channel released at its task's end keeps the stale-handle fault (sdk/core/task.vok respond).
 * The slot remembers how its last 64 generations ended; an older id answers closed. Per thread, as callers write
 * its open flag. */
static VOK_TLS Channel released;
static Channel *stale(Channel *channel, uint64_t generation) {
    if (generation >= (uint64_t)channel->generation) return NULL;
    uint64_t age = (uint64_t)channel->generation - generation;
    return age > 64 || ((channel->closed_ends >> (generation & 63)) & 1) ? &released : NULL;
}
/* Out of line, so the local lookup below stays small enough to inline. */
static __attribute__((noinline)) Channel *crossing_of(uint64_t index, uint64_t generation, const char *key, int64_t key_length) {
    Channel *channel = NULL;
    if (index >= 1 && index <= VOK_HANDLE_INDEX_MASK) {
        _Atomic(Channel *) *chunk = atomic_load_explicit(&crossings[(index - 1) >> CROSSING_CHUNK_BITS], memory_order_acquire);
        if (chunk) channel = atomic_load_explicit(&chunk[(index - 1) & (CROSSING_CHUNK - 1)], memory_order_acquire);
    }
    if (!channel) return NULL;
    pthread_mutex_lock(&channel->lock);
    if (!channel->live || channel->generation != generation) { Channel *found = stale(channel, generation); pthread_mutex_unlock(&channel->lock); return found; }
    if (matches(channel, key, key_length)) return channel;
    pthread_mutex_unlock(&channel->lock); return NULL;
}
/* The live channel of ID (of KEY's type, when given), locked when crossing; or NULL. */
static inline Channel *channel_of(int64_t id, const char *key, int64_t key_length) {
    uint64_t index = (uint64_t)(id & VOK_HANDLE_INDEX_MASK), minted = (uint64_t)(id >> VOK_HANDLE_INDEX_BITS) & VOK_HANDLE_THREAD_MASK, generation = (uint64_t)id >> VOK_HANDLE_GENERATION_SHIFT;
    if (minted == 0) return crossing_of(index, generation, key, key_length);
    Channel *channel = minted == own_tag && index >= 1 && index <= channel_count ? channels[index - 1] : NULL;
    if (!channel) return NULL;
    if (!channel->live || channel->generation != generation) return stale(channel, generation);
    return matches(channel, key, key_length) ? channel : NULL;
}
/* A local channel's waiters queue oldest first. Each queued value goes to the
 * oldest receiver, reserved for it as it wakes, so a receive that comes later
 * cannot take it first and no other receiver wakes for nothing. Senders, and
 * every waiter of a closed channel, wake to check again. */
static void waiter_append(Channel *channel, Waiter *waiter) {
    waiter->next = NULL;
    if (channel->waiters_tail) channel->waiters_tail->next = waiter;
    else channel->waiters = waiter;
    channel->waiters_tail = waiter;
}
static void waiter_remove(Channel *channel, Waiter *target) {
    Waiter *prev = NULL;
    for (Waiter **link = &channel->waiters; *link; prev = *link, link = &(*link)->next) {
        if (*link == target) {
            *link = target->next;
            if (channel->waiters_tail == target) channel->waiters_tail = prev;
            target->next = NULL;
            return;
        }
    }
}
static void wake_channel(Channel *channel) {
    /* A Ready set watching the channel (system.c Ready.channel) hears of each change once, under the lock. */
    if (channel->watch) { vok_io_signal(channel->watch); channel->watch = NULL; }
    if (!channel->crossing) {
        Waiter *prev = NULL;
        Waiter **link = &channel->waiters;
        while (*link) {
            Waiter *waiter = *link;
            if (waiter->receiving && channel->open) {
                if (channel->count > channel->reserved) {
                    channel->reserved++; waiter->handed = 1; waiter->listed = 0;
                    *link = waiter->next;
                    if (channel->waiters_tail == waiter) channel->waiters_tail = prev;
                    waiter->next = NULL;
                    enqueue_next(waiter->task); continue;
                }
            } else vok_task_wake(waiter->task);
            prev = waiter;
            link = &waiter->next;
        }
        return;
    }
    /* As on a local channel, each queued value is reserved for the oldest receiver and only it is signalled: when every
     * waiter woke to race for the value, a receive that came later often won, and a pool's waits had a p99 8x its p50.
     * Each waiter leaves the list as it is signalled, so it knows a signal is coming; the signal is sent under the
     * lock, before it can close it. */
    Waiter *prev = NULL;
    Waiter **link = &channel->waiters;
    while (*link) {
        Waiter *waiter = *link;
        if (waiter->receiving && channel->open) {
            if (channel->count <= channel->reserved) { prev = waiter; link = &waiter->next; continue; }
            channel->reserved++; waiter->handed = 1;
        }
        *link = waiter->next;
        if (channel->waiters_tail == waiter) channel->waiters_tail = prev;
        waiter->next = NULL; waiter->listed = 0; vok_io_signal(waiter->signal);
    }
}
static void signalled(void *user, Vok_IOResult result) {
    (void)result; Waiter *waiter = user; waiter->fired = 1; vok_task_wake(waiter->task);
}
static int receiver_queued(Channel *channel) {
    for (Waiter *w = channel->waiters; w; w = w->next) if (w->receiving) return 1;
    return 0;
}
static void release_closed(Vok_Context *context, Channel *channel);
/* Queue SELF last on a local channel and park; 0, or the fault. A receiver
 * that ends its wait with a fault gives a value handed to it to the next. */
static int32_t wait_local(Vok_Context *context, Channel *channel, Waiter *self, int receiving) {
    self->receiving = receiving; self->handed = 0; self->next = NULL; self->listed = 1;
    waiter_append(channel, self);
    if (vok_profile_on) { vok_profile_reason = PROFILE_FOR_CHANNEL; vok_profile_resource = ((int64_t)channel->generation << 32) | channel->index; }
    const uint32_t generation = channel->generation;
    int32_t status = vok_task_park(context);
    /* The channel ended while SELF was parked, and its slot may serve another by now: what it counts is not SELF's. */
    const int same = channel->generation == generation;
    if (self->listed) {
        if (same) waiter_remove(channel, self);
        self->listed = 0;
    }
    if (status && self->handed && same) { self->handed = 0; channel->reserved--; wake_channel(channel); }
    release_closed(context, channel);
    return status;
}
/* Park until the channel changes, or STOP (when given) is set by another wake of the task (vok_cell_wait's timer); 0,
 * or the fault (11, 12 or 13). A crossing channel is unlocked while parked and locked again after. A RECEIVING waiter
 * queues last and wakes with a value reserved for it, HANDED; one that ends with a fault gives it to the next. */
static int32_t wait_channel_until(Vok_Context *context, Channel *channel, const int *stop, int receiving, int *handed) {
    Waiter self = {vok_task_current(context), NULL, NULL, 1, 0, receiving, 0};
    if (!channel->crossing) {
        int32_t status = wait_local(context, channel, &self, receiving);
        if (handed) *handed = self.handed;
        return status;
    }
    Vok_Scheduler *scheduler = of(context);
    if (vok_services_signal_open(scheduler->world, 0, signalled, &self, &self.signal)) return VOK_FAULT_MEMORY;
    waiter_append(channel, &self);
    const uint32_t generation = channel->generation;
    pthread_mutex_unlock(&channel->lock);
    int32_t status = 0;
    while (!self.fired && !status && !(stop && *stop)) {
        if (vok_profile_on) { vok_profile_reason = PROFILE_FOR_CHANNEL; vok_profile_resource = ((int64_t)channel->generation << 32) | channel->index; }
        status = park_task(scheduler, 1);
    }
    if (!self.fired) {
        /* Cancelled or stopped: leave the list and signal the operation closed
         * ourselves unless a waker already did; it still points at this frame. */
        pthread_mutex_lock(&channel->lock);
        if (self.listed) {
            waiter_remove(channel, &self);
            self.listed = 0; vok_io_signal(self.signal);
        }
        pthread_mutex_unlock(&channel->lock);
        while (!self.fired) park_task(scheduler, 0);
    }
    pthread_mutex_lock(&channel->lock);
    /* Another channel may have its slot by now, as in wait_local. */
    if (status && self.handed && channel->generation == generation) { self.handed = 0; channel->reserved--; wake_channel(channel); }
    if (handed) *handed = self.handed;
    return status;
}
static int32_t wait_channel(Vok_Context *context, Channel *channel) { return wait_channel_until(context, channel, NULL, 0, NULL); }
static void retire_channel(Vok_Context *context, Channel *channel);
static void free_slot(Channel *channel);
static void release_channel(Vok_Context *context, Vok_TaskDefer *defer) {
    Channel *channel = (Channel *)defer;
    if (channel->crossing) pthread_mutex_lock(&channel->lock);
    retire_channel(context, channel);
    if (channel->crossing) pthread_mutex_unlock(&channel->lock);
    free_slot(channel);
}
/* Drops what CHANNEL holds and ends its generation; a crossing one's lock is held. */
static void retire_channel(Vok_Context *context, Channel *channel) {
    channel->open = 0; wake_channel(channel);
    for (uint64_t i = 0; i < channel->count; i++) {
        uint64_t slot = (channel->head + i) % channel->capacity;
        channel->drop(context, channel->items + slot * channel->size);
        if (channel->holds) vok_heap_release_hold(&channel->holds[slot]);
    }
    /* A reused slot starts a new cell: its version counts that cell's stores only (Cell.version, Cell.wait). */
    free(channel->items); channel->items = NULL; channel->count = channel->reserved = 0; channel->version = 0;
    free(channel->holds); channel->holds = NULL;
    vok_value_code_release(channel->managed); channel->managed = NULL;
    channel->closed_ends &= ~(1ull << (channel->generation & 63)); channel->live = 0; channel->generation++; channel->waiters = channel->waiters_tail = NULL; channel->owner_scheduler = NULL;
}
/* Puts a retired CHANNEL's slot on its table's free list. */
static void free_slot(Channel *channel) {
    if (channel->crossing) {
        pthread_mutex_lock(&crossings_lock); channel->free = crossings_free; crossings_free = channel; pthread_mutex_unlock(&crossings_lock);
    } else { channel->free = channels_free; channels_free = channel; }
}
/* A channel closed, drained and with no task parked on it is released at once, not at its task's end: a long task
 * that opens and closes a channel a second filled the table (1,048,576 channels on vok.sh, 10/15). A crossing
 * one is released so only on the thread whose task list holds its defer, the one that made it: another thread's list
 * is not this one's to change. Kept to its thread's end, the cells an engine closed filled the crossing table: a
 * process that opened ClickBench's 812 segments 65 times ended with R011 at 1.2 GB of 10. The caller holds the lock. */
static void release_closed(Vok_Context *context, Channel *channel) {
    if (channel->open || !channel->live || channel->count || channel->reserved || channel->waiters) return;
    if (channel->crossing) {
        Vok_Scheduler *scheduler = of(context);
        if (!scheduler || channel->owner_scheduler != scheduler || !channel->defer.task) return;
    }
    vok_task_undefer(&channel->defer); retire_channel(context, channel);
    channel->closed_ends |= 1ull << ((channel->generation - 1) & 63);
    free_slot(channel);
}
void vok_task_counts(uint64_t out[3]) {
    out[0] = out[1] = out[2] = 0;
    for (int64_t i = 0; here && i < here->capacity; i++) if (here->table[i]) out[0]++;
    for (uint32_t i = 0; i < channel_count; i++) if (channels[i]->live) out[1]++;
    pthread_mutex_lock(&crossings_lock);
    uint32_t made = crossing_count, unused = 0;
    for (Channel *channel = crossings_free; channel; channel = channel->free) unused++;
    pthread_mutex_unlock(&crossings_lock);
    out[2] = made - unused;
}
/* A released slot of the process's crossing table, in O(1); else a new one. */
static Channel *new_crossing(void) {
    pthread_mutex_lock(&crossings_lock);
    Channel *channel = crossings_free;
    if (channel) { crossings_free = channel->free; channel->free = NULL; }
    else if (crossing_count < VOK_HANDLE_INDEX_MASK) {
        uint32_t at = crossing_count;
        _Atomic(Channel *) *chunk = atomic_load_explicit(&crossings[at >> CROSSING_CHUNK_BITS], memory_order_relaxed);
        if (!chunk && (chunk = calloc(CROSSING_CHUNK, sizeof(*chunk)))) atomic_store_explicit(&crossings[at >> CROSSING_CHUNK_BITS], chunk, memory_order_release);
        if (chunk && (channel = calloc(1, sizeof(*channel)))) {
            channel->index = at; pthread_mutex_init(&channel->lock, NULL); crossing_count++;
            atomic_store_explicit(&chunk[at & (CROSSING_CHUNK - 1)], channel, memory_order_release);
        }
    }
    pthread_mutex_unlock(&crossings_lock);
    return channel;
}
/* A released slot of the thread's table, in O(1); else a new one; a crossing one from the process's table. */
static Channel *new_channel(int crossing) {
    if (crossing) return new_crossing();
    Channel ***table = &channels, **released_slots = &channels_free;
    uint32_t *count = &channel_count, *capacity = &channel_capacity;
    Channel *channel = *released_slots;
    if (channel) { *released_slots = channel->free; channel->free = NULL; }
    if (!channel && *count < VOK_HANDLE_INDEX_MASK) {
        if (*count == *capacity) {
            uint32_t grown_capacity = *capacity ? *capacity * 2 : CHANNEL_TABLE_INITIAL_CAPACITY;
            Channel **grown = realloc(*table, grown_capacity * sizeof(*grown));
            if (grown) { *table = grown; *capacity = grown_capacity; }
        }
        if (*count < *capacity && (channel = calloc(1, sizeof(*channel)))) {
            channel->index = *count; (*table)[(*count)++] = channel;
        }
    }
    return channel;
}
int32_t vok_channel_create(Vok_Context *context, int64_t capacity, const char *key, int64_t key_length,
                               uint64_t size, Vok_ChannelDrop drop, const Vok_ValueLayout *managed,
                               int64_t crossing, Vok_ChannelMark mark, int64_t *id) {
    if (!vok_span_ok((uintptr_t)key, key_length)) return refuse(BAD_SPAN);
    *id = 0;
    if (!of(context)) return refuse(NO_TASKS);
    if (capacity < 1 || capacity > CHANNEL_MAX_CAPACITY) return vok_fault_because(VOK_FAULT_ASSERTION, "a channel's capacity is under 1 or over the most a channel holds");
    uint64_t item = size ? size : 1;
    unsigned char *items = calloc((size_t)capacity, (size_t)item);
    int retained = !crossing && managed && of(context)->heap;
    Vok_HeapHold *holds = retained ? calloc((size_t)capacity, sizeof(*holds)) : NULL;
    Channel *channel = items && (!retained || holds) ? new_channel(crossing != 0) : NULL;
    if (!channel) { free(items); free(holds); return VOK_FAULT_MEMORY; }
    if (crossing) pthread_mutex_lock(&channel->lock);
    channel->live = 1; channel->open = 1; channel->crossing = crossing != 0;
    channel->key = key; channel->key_length = key_length; channel->size = item; channel->capacity = (uint64_t)capacity;
    channel->head = channel->count = channel->reserved = 0; channel->waiters = channel->waiters_tail = NULL;
    channel->items = items; channel->drop = drop; channel->mark = crossing ? mark : NULL; channel->holds = holds; channel->managed = managed;
    channel->owner_scheduler = of(context);
    vok_value_code_retain(managed);
    channel->defer.run = release_channel; vok_task_defer(context, &channel->defer);
    if (!own_tag) own_tag = vok_thread_tag();
    uint64_t minted = crossing ? 0 : own_tag;
    *id = ((int64_t)channel->generation << VOK_HANDLE_GENERATION_SHIFT) | (int64_t)(minted << VOK_HANDLE_INDEX_BITS) | (channel->index + 1);
    unlock_channel(channel);
    return 0;
}
int32_t vok_channel_send(Vok_Context *context, int64_t id, const char *key, int64_t key_length, void *value, int64_t mode, Vok_ChannelDrop drop, int64_t *sent) {
    *sent = 0;
    Channel *channel = channel_of(id, key, key_length);
    if (!channel) { drop(context, value); return (mode & VOK_CHANNEL_WEAK) ? 0 : refuse(NO_CHANNEL); }
    if (channel->crossing && channel->managed && vok_value_transfer(channel->managed, value)) {
        unlock_channel(channel);
        drop(context, value);
        return unsent("an item sent on a crossing channel", NULL);
    }
    if ((mode & VOK_CHANNEL_NONBLOCKING) &&
        (!channel->open || (channel->count == channel->capacity && !(mode & VOK_CHANNEL_REPLACE)))) {
        unlock_channel(channel);
        drop(context, value);
        return 0;
    }
    uint32_t generation = channel->generation;
    if (channel->mark) channel->mark(value);
    /* The value waits outside every frame: hold it while other tasks run. */
    Vok_HeapHold pending = {0};
    if (channel->holds && channel->open && channel->count == channel->capacity)
        vok_heap_hold(of(context)->heap, &pending, channel->managed, value);
    /* Replacing: a full channel drops its oldest value (after the lock,
     * below) instead of waiting, so a capacity-1 channel holds the latest. */
    unsigned char *replaced = NULL;
    if ((mode & VOK_CHANNEL_REPLACE) && channel->open && channel->count == channel->capacity) {
        replaced = malloc((size_t)channel->size);
        if (!replaced) { vok_heap_release_hold(&pending); unlock_channel(channel); drop(context, value); return VOK_FAULT_MEMORY; }
        memcpy(replaced, channel->items + channel->head * channel->size, (size_t)channel->size);
        if (channel->holds) vok_heap_release_hold(&channel->holds[channel->head]);
        channel->head = (channel->head + 1) % channel->capacity; channel->count--;
        /* Both local and crossing channels keep handed reservations intact: the send below refills the slot under the same lock. */
    }
    while (channel->open && channel->count == channel->capacity) {
        int32_t status = wait_channel(context, channel);
        if (status) { vok_heap_release_hold(&pending); unlock_channel(channel); drop(context, value); return status; }
        if (channel->generation != generation) break;   /* released meanwhile: closed */
    }
    vok_heap_release_hold(&pending);
    if (!channel->open || channel->generation != generation) { unlock_channel(channel); drop(context, value); return 0; }
    uint64_t slot = (channel->head + channel->count) % channel->capacity;
    memcpy(channel->items + slot * channel->size, value, (size_t)channel->size);
    if (channel->holds) vok_heap_hold(of(context)->heap, &channel->holds[slot], channel->managed, channel->items + slot * channel->size);
    channel->count++; channel->version++; *sent = 1; wake_channel(channel);
    unlock_channel(channel);
    if (replaced) { drop(context, replaced); free(replaced); }   /* the channel may be reused by now */
    return 0;
}
/* vok/task lasting: channel ID is released when its thread's root task ends, not the task that made it. A stored
 * statement runs in a task of its own; a cold segment's cells it made there faulted (R014) once it ended. */
int64_t vok_channel_last(int32_t *status, Vok_Context *context, int64_t id) {
    (void)status;
    Channel *channel = channel_of(id, NULL, 0);
    if (!channel || channel == &released || !channel->defer.run) {
        if (channel && channel != &released) unlock_channel(channel);
        return 0;
    }
    /* A crossing channel's defer belongs to its creator's thread: never mutate another thread's Task.deferred list. */
    if (channel->crossing && channel->owner_scheduler != of(context)) {
        unlock_channel(channel);
        return 0;
    }
    int lasting = vok_task_defer_root(context, &channel->defer);
    unlock_channel(channel);
    return lasting;
}
/* vok/task permanent: crossing channel ID is released by no task and no thread, only by the process's end. The registry of
 * Atomics waiters belonged to the first thread that ran a VM; once that thread ended every other VM's close faulted (R014). */
int64_t vok_channel_permanent(int32_t *status, Vok_Context *context, int64_t id) {
    (void)status;
    Channel *channel = channel_of(id, NULL, 0);
    if (!channel || channel == &released) return 0;
    int kept = channel->crossing && channel->owner_scheduler == of(context);
    if (kept) vok_task_undefer(&channel->defer);
    unlock_channel(channel);
    return kept;
}
/* Task.Cell.version: the stores of cell ID so far (its initial value is the first). */
int64_t vok_cell_version(int32_t *status, Vok_Context *context, int64_t id) {
    (void)context; Channel *channel = channel_of(id, NULL, 0);
    if (!channel) { *status = refuse(NO_CHANNEL); return 0; }
    int64_t version = (int64_t)channel->version; unlock_channel(channel); return version;
}
/* Task.Cell.wait: park until cell ID's version is not SEEN, it is closed, or MILLISECONDS pass (no limit when negative);
 * its version then. A store wakes the task from any thread (wake_channel), so a waiter takes no CPU and no poll interval
 * delays it. */
int64_t vok_cell_wait(int32_t *status, Vok_Context *context, int64_t id, int64_t seen, int64_t milliseconds) {
    Vok_Scheduler *scheduler = of(context);
    /* Give cleanup one return, then fault even when a wrapper reloads the version or changes cells. */
    if (scheduler && vok_task_cancelled(scheduler->current) && (seen == -1 || scheduler->current->cell_cancelled)) {
        *status = VOK_FAULT_CANCELLED; return 0;
    }
    Channel *channel = channel_of(id, NULL, 0);
    if (!channel) { *status = refuse(NO_CHANNEL); return 0; }
    uint32_t generation = channel->generation;
    if (!scheduler || !channel->crossing || milliseconds == 0 || !channel->open || (int64_t)channel->version != seen) {
        int64_t version = (int64_t)channel->version; unlock_channel(channel); return version;
    }
    Sleeper sleep = {scheduler->current, 0}; Vok_IOOp *timer = NULL;
    if (milliseconds > 0 && vok_services_timer(scheduler->world, (uint64_t)milliseconds, slept, &sleep, &timer)) {
        unlock_channel(channel); *status = refuse(NO_TIMER); return 0;
    }
    int32_t fault = 0;
    while (!fault && !sleep.fired && channel->open && channel->generation == generation && (int64_t)channel->version == seen)
        fault = wait_channel_until(context, channel, &sleep.fired, 0, NULL);
    int64_t version = (int64_t)channel->version; unlock_channel(channel);
    /* The timer callback points at this frame: cancel it and wait for its completion before returning. */
    if (timer && !sleep.fired) { vok_io_cancel(timer); while (!sleep.fired) park_task(scheduler, 0); }
    if (fault == VOK_FAULT_CANCELLED) { scheduler->current->cell_cancelled = 1; return -1; }
    if (fault) { *status = fault; return 0; }
    return version;
}
/* A live host's revision (runtime/live.vok): one more for each publication and each rejected build. Tasks that wait for
 * it (sdk/core/live.vok changed: a development page's channel) park on a loop signal each, as a crossing channel's
 * waiters do, so a publication wakes them at once and an idle page takes no CPU. */
typedef void (*LiveSignalFn)(Vok_IOOp *);
static pthread_mutex_t live_lock = PTHREAD_MUTEX_INITIALIZER;
static uint64_t live_revision;
static Waiter *live_waiters;
VOK_HOOK(LiveSignalFn) live_signal_hook;
void vok_live_notify(void) {
    pthread_mutex_lock(&live_lock);
    live_revision++;
    LiveSignalFn signal_fn = atomic_load_explicit(&live_signal_hook, memory_order_acquire);
    while (live_waiters) {
        Waiter *waiter = live_waiters; live_waiters = waiter->next;
        waiter->next = NULL; waiter->listed = 0;
        if (signal_fn) signal_fn(waiter->signal);
    }
    pthread_mutex_unlock(&live_lock);
}
/* Live.changed: park until the revision is not SEEN or MILLISECONDS pass (no limit when negative); the revision then. */
int64_t vok_live_wait(int32_t *status, Vok_Context *context, int64_t seen, int64_t milliseconds) {
    Vok_Scheduler *scheduler = of(context);
    pthread_mutex_lock(&live_lock);
    if (!scheduler || milliseconds == 0 || (int64_t)live_revision != seen) {
        int64_t revision = (int64_t)live_revision; pthread_mutex_unlock(&live_lock); return revision;
    }
    Sleeper sleep = {scheduler->current, 0}; Vok_IOOp *timer = NULL;
    if (milliseconds > 0 && vok_services_timer(scheduler->world, (uint64_t)milliseconds, slept, &sleep, &timer)) {
        pthread_mutex_unlock(&live_lock); *status = refuse(NO_TIMER); return 0;
    }
    Waiter self = {vok_task_current(context), live_waiters, NULL, 1, 0, 0, 0};
    if (vok_services_signal_open(scheduler->world, 0, signalled, &self, &self.signal)) {
        pthread_mutex_unlock(&live_lock);
        if (timer) { vok_io_cancel(timer); while (!sleep.fired) park_task(scheduler, 0); }
        *status = VOK_FAULT_MEMORY; return 0;
    }
    atomic_store_explicit(&live_signal_hook, vok_io_signal, memory_order_release);
    live_waiters = &self;
    pthread_mutex_unlock(&live_lock);
    int32_t fault = 0;
    while (!self.fired && !sleep.fired && !fault) fault = park_task(scheduler, 1);
    if (!self.fired) {
        /* Timed out or cancelled: leave the list and close the signal ourselves unless a notify already did; its
         * callback points at this frame. */
        pthread_mutex_lock(&live_lock);
        if (self.listed) {
            for (Waiter **link = &live_waiters; *link; link = &(*link)->next) if (*link == &self) { *link = self.next; break; }
            self.listed = 0; vok_io_signal(self.signal);
        }
        pthread_mutex_unlock(&live_lock);
        while (!self.fired) park_task(scheduler, 0);
    }
    if (timer && !sleep.fired) { vok_io_cancel(timer); while (!sleep.fired) park_task(scheduler, 0); }
    if (fault) { *status = fault; return 0; }
    pthread_mutex_lock(&live_lock);
    int64_t revision = (int64_t)live_revision;
    pthread_mutex_unlock(&live_lock);
    return revision;
}
int32_t vok_channel_wait(Vok_Context *context, int64_t id, int64_t *ready) {
    *ready = 0;
    Channel *channel = channel_of(id, NULL, 0);
    if (!channel) return refuse(NO_CHANNEL);
    uint32_t generation = channel->generation;
    if (!channel->crossing) {
        /* Behind receivers already queued, even when a value is queued: it is theirs. */
        while (channel->open && (receiver_queued(channel) || channel->count <= channel->reserved)) {
            Waiter self = {vok_task_current(context), NULL, NULL, 1, 0, 0, 0};
            int32_t status = wait_local(context, channel, &self, 1);
            if (status) return status;
            if (channel->generation != generation) return 0;
            if (self.handed) { *ready = 1; return 0; }
        }
        *ready = channel->count > channel->reserved; channel->reserved += (uint64_t)*ready;
        return 0;
    }
    /* Behind receivers already queued, as on a local channel. */
    while (channel->open && (receiver_queued(channel) || channel->count <= channel->reserved)) {
        int handed = 0;
        int32_t status = wait_channel_until(context, channel, NULL, 1, &handed);
        if (status) { unlock_channel(channel); return status; }
        if (channel->generation != generation) { unlock_channel(channel); return 0; }
        if (handed) { *ready = 1; unlock_channel(channel); return 0; }
    }
    *ready = channel->count > channel->reserved; channel->reserved += (uint64_t)*ready;
    unlock_channel(channel); return 0;
}
/* Task.Reply.wait: vok_channel_wait that gives up once MILLISECONDS pass (none when negative): 1 with a value
 * reserved for the caller, 0 at the deadline or once the channel is closed and empty. The deadline is a timer of the
 * waiter, not a task: Task.within's helper task cost 1.3 us of a 69 ns answer (tests/sdk/task/reply). */
int64_t vok_channel_wait_within(int32_t *status, Vok_Context *context, int64_t id, int64_t milliseconds) {
    Vok_Scheduler *scheduler = of(context);
    Channel *channel = scheduler ? channel_of(id, NULL, 0) : NULL;
    if (!channel) { *status = refuse(NO_CHANNEL); return 0; }
    uint32_t generation = channel->generation;
    Sleeper sleep = {scheduler->current, milliseconds == 0}; Vok_IOOp *timer = NULL;
    int32_t fault = 0; int handed = 0;
    while (!fault && !handed && !sleep.fired && channel->open && channel->generation == generation
           && (receiver_queued(channel) || channel->count <= channel->reserved)) {
        if (!timer && milliseconds > 0 && vok_services_timer(scheduler->world, (uint64_t)milliseconds, slept, &sleep, &timer)) {
            fault = refuse(NO_TIMER); break;
        }
        fault = wait_channel_until(context, channel, &sleep.fired, 1, &handed);
    }
    int64_t ready = handed;
    if (!ready && !fault && channel->generation == generation && !receiver_queued(channel)) {
        ready = channel->count > channel->reserved; channel->reserved += (uint64_t)ready;
    }
    unlock_channel(channel);
    /* The timer callback points at this frame: cancel it and wait for its completion before returning. */
    if (timer && !sleep.fired) { vok_io_cancel(timer); while (!sleep.fired) park_task(scheduler, 0); }
    if (fault) *status = fault;
    return ready;
}
/* A kept copy made of this thread's own buffers (Task.Cell.loadLocal): the value is encoded into one scratch
 * buffer and decoded into fresh buffers this thread owns, and the shared copy is dropped. A shared buffer's count
 * changes atomically on every dup and drop (compiler/ownership.vok), so threads that keep copying parts of one shared
 * value (VokDB's read view: a Table per statement) contend on its counts' cache lines, and more threads ran slower
 * than one. A value past LOCAL_COPY_MAX, or one the walk cannot encode, stays the shared copy: the result is the same
 * value either way. */
enum { LOCAL_COPY_MAX = 64 << 20 };
static void localize(Vok_Context *context, const Vok_ValueLayout *layout, void *out, uint64_t size) {
    uint64_t length = 0;
    if (!context || vok_value_encode(layout, out, NULL, LOCAL_COPY_MAX, &length) || length > LOCAL_COPY_MAX) return;
    unsigned char *data = malloc(length ? length : 1);
    void *copy = calloc(1, size ? size : 1);
    if (!data || !copy || vok_value_encode(layout, out, data, length, &length) ||
        vok_value_decode(layout, data, length, copy, context)) { free(data); free(copy); return; }
    free(data);
    vok_value_drop(layout, out, context);
    if (size) memcpy(out, copy, (size_t)size);
    free(copy);
}
static int32_t channel_take(Vok_Context *context, int64_t id, const char *key, int64_t key_length, void *out,
                             int64_t keep, Vok_ChannelMark dup, const Vok_ValueLayout *local) {
    Channel *channel = channel_of(id, key, key_length);
    if (!channel) return refuse(NO_CHANNEL);
    /* Keeping: a copy of the oldest value, which stays queued (a capacity-1
     * crossing channel read as a cell, Task.Cell.load); DUP adds its reference
     * under the lock, before a replacing send could drop it. */
    if (keep) {
        if (channel->count == 0) { unlock_channel(channel); return refuse("Task.Cell.load: the cell holds no value"); }
        const uint64_t size = channel->size;
        memcpy(out, channel->items + channel->head * channel->size, (size_t)channel->size);
        if (dup) dup(out);
        unlock_channel(channel);
        if (local && dup) localize(context, local, out, size);
        return 0;
    }
    /* A wait reserved it (receive is a wait, then a take with no suspension
     * between): another thread's receive cannot take it first. */
    if (channel->reserved == 0) { unlock_channel(channel); return refuse("a receive took an item no wait had reserved (the runtime's own order was broken)"); }
    channel->reserved--;
    memcpy(out, channel->items + channel->head * channel->size, (size_t)channel->size);
    if (channel->holds) vok_heap_release_hold(&channel->holds[channel->head]);
    channel->head = (channel->head + 1) % channel->capacity; channel->count--; wake_channel(channel);
    release_closed(context, channel); unlock_channel(channel);
    return 0;
}
int32_t vok_channel_take(Vok_Context *context, int64_t id, const char *key, int64_t key_length, void *out,
                             int64_t keep, Vok_ChannelMark dup) {
    return channel_take(context, id, key, key_length, out, keep, dup, NULL);
}
int32_t vok_channel_take_local(Vok_Context *context, int64_t id, const char *key, int64_t key_length, void *out,
                                   int64_t keep, Vok_ChannelMark dup, const Vok_ValueLayout *local) {
    return channel_take(context, id, key, key_length, out, keep, dup, local);
}
/* _channel_exchange (compiler/llvm.vok emitExchange): VALUE's SIZE bytes move into channel TO, then the value channel
 * BACK holds moves into them, by address throughout (the JS Heap at each coroutine switch). A receiver of TO waiting in
 * its own exchange gets the bytes straight into its slot, with no copy through the channel: one copy a switch, where
 * a send, a take and a zeroing were three (0.36 of 0.59 µs a JS await, 10/17). VALUE is zeroed once its bytes left
 * (or a closed TO dropped them), so no drop runs twice and no parked frame keeps a stale copy: the Ref collector traces
 * parked tasks' frames (runtime/heap.c mark_frames), and a stale Heap led it into Refs the other side had freed (a
 * segfault in walk_value under VOK_GC_STRESS, TFB /updates without HTTP, 10/17). A BACK closed empty faults: the
 * value went with the task on the other side. SENT reports whether TO took it. */
int32_t vok_channel_exchange(Vok_Context *context, int64_t to, int64_t back, const char *key, int64_t key_length,
                                 void *value, int64_t size, Vok_ChannelDrop drop, int64_t *sent) {
    *sent = 0;
    if (!vok_span_ok((uintptr_t)key, key_length)) return refuse(BAD_SPAN);
    Channel *channel = channel_of(to, key, key_length);
    Waiter **link = NULL;
    if (channel && !channel->crossing && channel->open && channel->count == 0) {
        link = &channel->waiters;
        while (*link && !(*link)->receiving) link = &(*link)->next;
        if (!*link || !(*link)->into) link = NULL;
    }
    if (link) {
        Waiter *waiter = *link;
        if (size > 0) memcpy(waiter->into, value, (size_t)size);
        waiter_remove(channel, waiter); waiter->delivered = 1; waiter->listed = 0;
        enqueue_next(waiter->task); *sent = 1;
        if (size > 0) memset(value, 0, (size_t)size);
    } else {
        if (channel) unlock_channel(channel);
        int32_t status = vok_channel_send(context, to, key, key_length, value, 0, drop, sent);
        if (size > 0) memset(value, 0, (size_t)size);
        if (status) return status;
    }
    channel = channel_of(back, key, key_length);
    if (!channel) { if (size > 0) memset(value, 0, (size_t)size); return refuse(NO_CHANNEL); }
    if (!channel->crossing) {
        uint32_t generation = channel->generation;
        while (channel->open && (receiver_queued(channel) || channel->count <= channel->reserved)) {
            Waiter self = {vok_task_current(context), NULL, NULL, 1, 0, 0, 0, value, 0};
            int32_t status = wait_local(context, channel, &self, 1);
            if (self.delivered) return status;
            if (status) { if (size > 0) memset(value, 0, (size_t)size); return status; }
            if (channel->generation != generation) { if (size > 0) memset(value, 0, (size_t)size); return refuse(NO_CHANNEL); }
            if (self.handed) return channel_take(context, back, key, key_length, value, 0, NULL, NULL);
        }
        if (channel->count <= channel->reserved) { if (size > 0) memset(value, 0, (size_t)size); return refuse("Task.exchange: no answer came on the channel"); }
        channel->reserved++;
        return channel_take(context, back, key, key_length, value, 0, NULL, NULL);
    }
    unlock_channel(channel);
    int64_t ready = 0;
    int32_t status = vok_channel_wait(context, back, &ready);
    if (status || !ready) { if (size > 0) memset(value, 0, (size_t)size); return status ? status : refuse("Task.exchange: no answer came on the channel"); }
    return channel_take(context, back, key, key_length, value, 0, NULL, NULL);
}
/* Task.tryReceive: reserve a queued value for the take that follows, without waiting; 1, or 0 when none is free (a local
 * channel's queued value belongs to a receiver already parked on it). */
int64_t vok_task_reserve(int32_t *status, Vok_Context *context, int64_t id) {
    (void)context; Channel *channel = channel_of(id, NULL, 0);
    if (!channel) { *status = refuse(NO_CHANNEL); return 0; }
    int64_t ready = channel->count > channel->reserved && (channel->crossing || !receiver_queued(channel));
    channel->reserved += (uint64_t)ready; unlock_channel(channel); return ready;
}
/* Ready.channel (runtime/system.c): SIGNAL fires once, from any thread, when the channel next changes (a value
 * queued, a take, its close or its release). NOW is 1 when it has a value to take or is closed already, or another
 * set watches it: the caller fires SIGNAL itself. */
int32_t vok_channel_watch(int64_t id, Vok_IOOp *signal, int64_t *now) {
    *now = 1;
    Channel *channel = channel_of(id, NULL, 0);
    if (!channel) return 0;
    if (channel->open && channel->count <= channel->reserved && !channel->watch) { channel->watch = signal; *now = 0; }
    unlock_channel(channel); return 0;
}
/* SIGNAL back from the channel: 1 when it still held it (the caller fires it), 0 when the channel signalled it. */
int vok_channel_unwatch(int64_t id, Vok_IOOp *signal) {
    Channel *channel = channel_of(id, NULL, 0);
    if (!channel) return 0;
    int held = channel->watch == signal; if (held) channel->watch = NULL;
    unlock_channel(channel); return held;
}
int32_t vok_channel_close(Vok_Context *context, int64_t id, int64_t *closed) {
    *closed = 0;
    Channel *channel = channel_of(id, NULL, 0);
    if (!channel) return refuse(NO_CHANNEL);
    *closed = channel->open; channel->open = 0; wake_channel(channel);
    release_closed(context, channel); unlock_channel(channel);
    return 0;
}
/* Task.Fault.message: the report of the fault the last join on this scheduler returned, taken once ("" when it had none). */
void vok_task_fault_report(int32_t *status, Vok_Context *context, Vok_OwnedSlice *out) {
    out->address = 0; out->length = 0;
    Vok_Scheduler *scheduler = of(context); char *text = scheduler ? scheduler->joined : NULL;
    if (!text) return;
    scheduler->joined = NULL;
    size_t length = strlen(text); void *data = length ? vok_buffer_allocate(context, length) : NULL;
    if (length && !data) { free(text); *status = VOK_FAULT_MEMORY; return; }
    if (length) memcpy(data, text, length);
    free(text);
    *out = (Vok_OwnedSlice){(uint64_t)(uintptr_t)data, (int64_t)length};
}
/* Non-destructive copy of a shared task's fault report so R011 during allocation leaves task->report intact. */
void vok_task_shared_report(int32_t *status, Vok_Context *context, int64_t id, Vok_OwnedSlice *out) {
    out->address = 0; out->length = 0;
    Vok_Scheduler *scheduler = of(context);
    Vok_Task *task = scheduler ? lookup(scheduler, id) : NULL;
    if (!task || !task->report) return;
    size_t length = strlen(task->report); void *data = length ? vok_buffer_allocate(context, length) : NULL;
    if (length && !data) { *status = VOK_FAULT_MEMORY; return; }
    if (length) memcpy(data, task->report, length);
    *out = (Vok_OwnedSlice){(uint64_t)(uintptr_t)data, (int64_t)length};
}
static pthread_once_t task_fork_once = PTHREAD_ONCE_INIT;
#ifndef _WIN32
/* A forked child (live.vok, compiler.vok) inherits no parent threads: drop stale parent TLS hazard pointers from
 * live_threads (dereferencing them in vok_live_held causes SIGSEGV) and reset the watchdog thread state. */
static void task_atfork_prepare(void) {
    pthread_mutex_lock(&live_threads_lock);
    pthread_mutex_lock(&watch_lock);
    pthread_mutex_lock(&crossings_lock);
    pthread_mutex_lock(&cancels_lock);
    pthread_mutex_lock(&vital_lock);
    pthread_mutex_lock(&live_lock);
}
static void task_atfork_parent(void) {
    pthread_mutex_unlock(&live_lock);
    pthread_mutex_unlock(&vital_lock);
    pthread_mutex_unlock(&cancels_lock);
    pthread_mutex_unlock(&crossings_lock);
    pthread_mutex_unlock(&watch_lock);
    pthread_mutex_unlock(&live_threads_lock);
}
static void task_atfork_child(void) {
    pthread_mutex_init(&live_threads_lock, NULL);
    pthread_mutex_init(&watch_lock, NULL);
    pthread_cond_init(&watch_cond, NULL);
    pthread_mutex_init(&crossings_lock, NULL);
    pthread_mutex_init(&cancels_lock, NULL);
    pthread_mutex_init(&vital_lock, NULL);
    pthread_mutex_init(&live_lock, NULL);
    live_thread_count = 0;
    if (live_registered && live_threads && live_thread_capacity > 0) {
        live_threads[live_thread_count++] = &vok_live_generation;
    }
    watch_list = NULL;
    watch_started = 0;
}
static void task_fork_setup(void) {
    pthread_atfork(task_atfork_prepare, task_atfork_parent, task_atfork_child);
}
#else
static void task_fork_setup(void) {}
#endif
static void task_fork_ensure(void) { pthread_once(&task_fork_once, task_fork_setup); }
