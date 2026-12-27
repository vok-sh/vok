// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// Calls that nobody awaits, Promises that are settled later and Promise.all: what this prints on Node, Vok prints.
let out = "";
function say(s: string): void { out += s + " "; }
function show(name: string): void { console.log(name + ": " + out); out = ""; }
async function now(k: number): Promise<number> { return k; }
async function wait(ms: number): Promise<void> { await new Promise<void>((r) => setTimeout(r, ms)); }
async function ticks(): Promise<void> { for (let i = 1; i < 7; i += 1) { await now(0); say(`${i}`); } }
async function two(k: number): Promise<number> { await now(1); return k; }
async function fails(name: string, ms: number): Promise<number> { await wait(ms); say(`x${name}`); if (ms >= 0) { throw new Error(name); } return 1; }
async function later(k: number, ms: number): Promise<number> { await wait(ms); say(`g${k}`); if (k < 0) { throw new Error("no"); } return k; }
async function refuses(k: number): Promise<number> { if (k > 0) { throw new Error(`r${k}`); } return k; }
async function loads(k: number, ms: number): Promise<number> { await wait(ms); say(`g${k}`); return k; }
async function save(k: number, ms: number): Promise<void> { await wait(ms); say(`s${k}`); }

// The turn in which a settled Promise, a list of them and a late one go on.
{ const t = ticks(); await Promise.resolve(1); say("A"); await t; show("resolve"); }
{ const t = ticks(); const v = await Promise.all([now(1), now(2)]); say(`A${v.length}`); await t; show("all settled"); }
{ const t = ticks(); const v = await Promise.all([two(1), now(2), two(3)]); say(`A${v.join(",")}`); await t; show("all late"); }
{ const t = ticks(); const v = two(1); const n = await v; say(`A${n}`); await t; show("late"); }

// new Promise: the executor runs at once, and its maker goes on.
{ const p = new Promise<number>((r) => { say("made"); setTimeout(() => { say("fired"); r(7); say("still"); }, 3); }); say("after"); say(`${await p}`); show("executor"); }
{ const a = new Promise<number>((r) => setTimeout(() => r(1), 6)); const b = new Promise<number>((r) => setTimeout(() => r(2), 2)); say(`${await a} ${await b}`); show("two executors"); }

// Promise.all is rejected by the first that fails, and the others run on.
{ try { await Promise.all([fails("late", 80), fails("early", 1)]); } catch (e) { say(`caught ${(e as Error).message}`); } await wait(120); show("first rejection"); }
{ try { await Promise.all([refuses(1), refuses(2), later(3, 4)]); } catch (e) { say(`caught ${(e as Error).message}`); } await wait(12); show("rejected already"); }
{ const a = refuses(1); const b = refuses(2); try { await b; } catch (e) { say((e as Error).message); } try { await a; } catch (e) { say((e as Error).message); } show("taken in the same turn"); }

// A call that is not awaited runs on when its caller has ended.
async function caller(): Promise<string> { save(1, 45); void save(2, 1); [3, 4].forEach(async (k) => { await wait(k * 30); say(`e${k}`); }); return "ok"; }
{ say(await caller()); await wait(180); show("not awaited"); }
const cache = new Map<string, Promise<number>>();
async function request(k: number): Promise<string> { cache.set("a" + k, loads(k, 2)); if (k > 1) { await wait(5); } return "ok"; }
{ say(await request(1)); say(await request(2)); await wait(6); say(`${await cache.get("a1")!} ${await cache.get("a2")!}`); show("kept for a later await"); }

// Many calls that end before they are awaited keep their values while their caller runs.
{ const many: Promise<number>[] = []; for (let k = 0; k < 6000; k += 1) { many.push(now(k)); } let sum = 0; for (const p of many) { sum += await p; } say(`${sum}`); show("many"); }

// The program goes on after its last line: timers, calls, and one that waits for what never comes does not hold it.
const never = new Promise<void>(() => {});
async function waits(): Promise<void> { await never; console.log("never"); }
void waits();
async function last(): Promise<void> { await wait(60); console.log("last"); setTimeout(() => console.log("a timer of the last"), 1); }
void last();
const id = setInterval(() => { console.log("interval"); clearInterval(id); }, 1);
console.log("end of main");
