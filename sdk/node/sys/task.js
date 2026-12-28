// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// Node leaf of vok/sys/task (sdk/sys/task.vok), export for export. One thread runs here: Task.thread and parallel
// are Promises on it (runtime.js _thread_spawn, _parallel), so an atomic and shared words are plain memory.

import os from "node:os";
import * as runtime from "../runtime.js";

// The fault names of runtime/process.c fault_name.
const FAULTS = new Map([
    [1, "index out of bounds"], [2, "division by zero"], [3, "integer overflow or conversion"], [4, "assertion failed"],
    [5, "shift out of range"], [6, "console"], [9, "stack exhausted"], [10, "no variant matched"], [11, "memory limit"],
    [12, "task cancelled"], [13, "deadlock"], [14, "used after it ended or closed"],
    [15, "no library has the declared function"], [16, "time limit exceeded"],
]);
export function vok_fault_named(code) { return `R${String(code).padStart(3, "0")} ${FAULTS.get(code) ?? "fault"}`; }
export function vok_task_fault_report() { return runtime.faultReport(); }
export function vok_task_contained_fault() { return runtime.containedFault(); }
export function vok_task_cores() { return os.availableParallelism(); }
export function vok_task_cores_allowed() { return os.availableParallelism(); }
// Node does not tell the stack it has left: a fixed share of its default 984 KiB.
export function vok_task_stack_left() { return 512 * 1024; }
export function vok_task_stack_top() { return 0; }
export function vok_task_nanos() { return Number(process.hrtime.bigint()); }
export function vok_task_past(at) { return performance.now() > at; }

// What tryReceive takes next: 1 when a value waits.
export function vok_task_reserve(queue) { const c = runtime.channelOf(queue); return c !== undefined && c.items.length > 0 ? 1 : 0; }
// Node runs no task that a cancel stops mid-wait: a shield has nothing to hold.
export function vok_task_shield(delta) { return 0; }
export function vok_task_deadline(milliseconds) { return 0; }
export function vok_task_fuel(ticks) { return 0; }
export function vok_task_turn() { return runtime.taskTurns(); }
// An async call: its task runs up to its first wait before the caller goes on (runtime/task.c vok_task_start).
export async function vok_task_start(id) { return runtime.taskStart(id); }
// The Promises of vok/task and the task of the timers (runtime/task.c).
export function vok_task_form(form) { return runtime.taskForm(form); }
export async function vok_task_resolve(id) { return runtime.taskSettle(id); }
export async function vok_task_unheard() { return runtime.taskUnheard(); }
export async function vok_task_gather(id) { return runtime.taskGather(id); }
export async function vok_task_gathered() { return runtime.taskGathered(); }
export async function vok_task_leave(id) { return runtime.taskLeave(id); }
export async function vok_task_idle(last) { return runtime.taskIdle(last); }
export async function vok_task_rest() { return runtime.taskRest(); }
export function vok_task_serving() { return runtime.taskServing(); }
// Task.within: join ID, cancelling it once MILLISECONDS pass (runtime/task.c vok_task_join_within).
export async function vok_task_join_within(id, milliseconds) {
    const timer = setTimeout(() => { runtime._task_cancel(id); }, Math.max(0, milliseconds));
    try { return await runtime._task_join(id); } finally { clearTimeout(timer); }
}
export function vok_task_share(id) { return runtime.taskShare(id); }
export async function vok_task_wait_shared(id, awaits) { return runtime.taskWaitShared(id, awaits); }
export async function vok_task_wait_shared_within(id, milliseconds) { return runtime.taskWaitSharedWithin(id, milliseconds); }
export function vok_task_shared_report(id) { return runtime.taskSharedReport(id); }
export function vok_task_retire_shared(id) { return runtime.taskRetireShared(id); }
export function vok_task_fail(text) { throw new runtime.Fault("R004", text); }
// A cell lives while the program does: nothing frees it early here.
export function vok_channel_last(id) { return 0; }
export function vok_channel_permanent(id) { return 0; }
export function vok_cell_version(id) {
    const c = runtime.channelOf(id); if (c === undefined) { throw new runtime.Fault("R014", "used after it ended or closed"); }
    return c.version;
}
export async function vok_cell_wait(id, seen, milliseconds) {
    const c = runtime.channelOf(id); if (c === undefined) { throw new runtime.Fault("R014", "used after it ended or closed"); }
    if (c.version !== seen || c.closed) { return c.version; }
    const until = milliseconds < 0 ? Infinity : performance.now() + milliseconds;
    while (c.version === seen && !c.closed) {
        const left = until - performance.now();
        if (left <= 0) break;
        // As natively, a cancelled task's wait answers -1 so it can release what it holds.
        try { await runtime.nextChange(c, Number.isFinite(left) ? left : -1); }
        catch (e) { if (e instanceof runtime.Fault && e.code === "R012") return -1; throw e; }
    }
    return c.version;
}

// Task.Reply.wait: 1 when a value waits, 0 once MILLISECONDS pass (none when negative) or the channel is closed and empty.
export async function vok_channel_wait_within(id, milliseconds) {
    const c = runtime.channelOf(id); if (c === undefined) { throw new runtime.Fault("R014", "used after it ended or closed"); }
    const until = milliseconds < 0 ? Infinity : performance.now() + milliseconds;
    while (c.items.length === 0 && !c.closed) {
        const left = until - performance.now();
        if (left <= 0) break;
        await runtime.nextChange(c, Number.isFinite(left) ? left : -1);
    }
    return c.items.length > 0 ? 1 : 0;
}

const atomics = []; const named = new Map();
export function vok_atomic_create(initial) { atomics.push(initial); return atomics.length; }
export function vok_atomic_global(name) {
    if (!named.has(name)) { named.set(name, vok_atomic_create(0)); }
    return named.get(name);
}
export function vok_atomic_load(handle, order) { return atomics[handle - 1]; }
export function vok_atomic_store(handle, value, order) { atomics[handle - 1] = value; return true; }
// Wrapping, as C11's fetch_add on an int64_t.
export function vok_atomic_fetch_add(handle, delta, order) {
    const before = atomics[handle - 1]; atomics[handle - 1] = Number(BigInt.asIntN(64, BigInt(before) + BigInt(delta)));
    return before;
}
export function vok_atomic_compare_exchange(handle, expected, desired, order) {
    if (atomics[handle - 1] !== expected) { return false; }
    atomics[handle - 1] = desired; return true;
}

function words(data) { return new DataView(data.buffer, data.byteOffset, data.byteLength); }
export function vok_words_aligned(data) { return data.byteOffset % 8 === 0; }
export function vok_words_load(data, index) { return Number(words(data).getBigInt64(index * 8, true)); }
export const vok_words_peek = vok_words_load;
export function vok_words_store(data, index, value) { words(data).setBigInt64(index * 8, BigInt(value), true); return true; }
export function vok_words_compare_exchange(data, index, expected, desired) {
    if (vok_words_load(data, index) !== expected) { return false; }
    return vok_words_store(data, index, desired);
}
