// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// A rejection that nobody takes ends the program, as in Node: the report on the standard error, and exit code 1.
async function wait(ms: number): Promise<void> { await new Promise<void>((r) => setTimeout(r, ms)); }
async function save(k: number): Promise<void> { await wait(1); if (k > 0) { throw new Error(`not saved ${k}`); } }
async function handler(): Promise<string> { void save(1); return "ok"; }
console.log(await handler());
await wait(50);
console.log("not reached");
