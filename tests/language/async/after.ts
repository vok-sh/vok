// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// The rejection comes after the last line of the program, and a timer that is due later does not run.
async function wait(ms: number): Promise<void> { await new Promise<void>((r) => setTimeout(r, ms)); }
async function save(k: number): Promise<void> { await wait(2); if (k > 0) { throw new Error(`not saved ${k}`); } }
setTimeout(() => console.log("not reached"), 60);
void save(1);
console.log("ok");
