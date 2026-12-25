// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// A loop goes on in the list, Map, Set or text that it began with when the variable or field is given another one while it runs: by the
// body, by an arrow or function that it calls, by a callback, or by other code while the body awaits. One that is added to is met.
type State = { items: number[] };
const sleep = (n: number): Promise<void> => new Promise<void>((r) => setTimeout(r, n));
class Q {
  l: number[] = [1, 2, 3]; m = new Map<string, number>([["a", 1], ["b", 2]]);
  reset(): void { this.l = [8]; this.m = new Map(); }
  run(): string { let t = ""; for (const x of this.l) { t += x; this.reset(); } return t; }
  pairs(): string { let t = ""; for (const [k, v] of this.m) { t += k + v; this.reset(); } return t; }
  keys(): string { let t = ""; for (const k of this.m.keys()) { t += k; this.reset(); } return t; }
  each(): string { let t = ""; this.l.forEach((x) => { t += x; this.reset(); }); this.l = [4, 5]; return t + this.l.map((x) => { this.reset(); return x; }).join(); }
}
class Slow { l: number[] = [1, 2, 3]; async run(): Promise<string> { let t = ""; for (const x of this.l) { t += x; await sleep(4); } return t; } }
class More { added: number[] = [1, 2]; async run(): Promise<string> { let t = ""; for (const x of this.added) { t += x; await sleep(4); } return t; } }
class Subs { subs: (() => void)[] = []; off(): void { this.subs = this.subs.filter((_, i) => i > 0); } fire(): void { for (const f of this.subs) { f(); } } }
class T { kids: T[] = []; n: number; constructor(n: number) { this.n = n; } }
class W { cur: T | null = null; }
let shared = [1, 2, 3]; let word = "abc";
function turnShared(): void { shared = [7]; word = "x"; }
function deep(): void { turnShared(); }
function resetOf(a: Q): void { a.l = [8, 9, 10, 11]; }

function shorter(): void { let l = [1, 2, 3]; const turn = (): void => { l = [7]; }; let t = ""; for (const x of l) { t += x; turn(); } console.log("shorter", t, l.length); }
function longer(): void { let l = [1, 2, 3]; const turn = (): void => { l = [7, 8, 9, 10]; }; let t = ""; for (const x of l) { t += x; if (x === 1) { turn(); } } console.log("longer", t, l.length); }
function fields(): void { let l = [{ n: 1 }, { n: 2 }]; const turn = (): void => { l = []; }; let t = 0; for (const { n } of l) { t += n; turn(); } console.log("fields", t, l.length); }
function items(): void { let l = [[1, 2], [3, 4]]; const turn = (): void => { l = []; }; let t = ""; for (const [a, b] of l) { t += a + b; turn(); } console.log("items", t, l.length); }
function sliced(): void { let l = ["a", "b", "c"]; const next = (): string[] => { l = l.slice(1); return l; }; let t = ""; for (const x of l) { t += x + next().length; } console.log("sliced", t); }
function entries(): void { let l = [1, 2, 3]; const turn = (): void => { l = []; }; let t = ""; for (const [i, x] of l.entries()) { t += i + ":" + x; turn(); } console.log("entries", t, l.length); }
function maps(): void {
  let m = new Map([["a", 1], ["b", 2]]); const turn = (): void => { m = new Map([["z", 9]]); }; let t = ""; for (const [k, v] of m) { t += k + v; turn(); } console.log("map", t, m.size);
  let s = new Set([1, 2, 3]); const clear = (): void => { s = new Set([9]); }; t = ""; for (const k of s) { t += k; clear(); } console.log("set", t, s.size);
  let text = "abc"; const other = (): void => { text = "xyzw"; }; t = ""; for (const c of text) { t += c; other(); } console.log("text", t, text);
}
function records(): void {
  let s: State = { items: [1, 2, 3] }; const turn = (): void => { s = { items: [9] }; }; let t = ""; for (const x of s.items) { t += x; turn(); } console.log("record", t, s.items.length);
  const k: State = { items: [1, 2, 3] }; const change = (): void => { k.items = [9, 8, 7, 6]; }; t = ""; for (const x of k.items) { t += x; change(); } console.log("field", t, k.items.length);
}
function callbacks(): void { let l = [1, 2, 3]; let t = ""; l.forEach((x) => { t += x; l = [7]; }); const m = l.map((x) => { l = []; return x; }); console.log("callbacks", t, m.length, l.length); }

export async function main(): Promise<void> {
  shorter(); longer(); fields(); items(); sliced(); entries(); maps(); records(); callbacks();
  console.log("class", new Q().run(), new Q().pairs(), new Q().keys(), new Q().each());
  const q = new Q(); let t = ""; for (const x of q.l) { t += x; resetOf(q); } console.log("given", t, q.l.length); t = ""; for (const x of q.l) { t += x; q.l = [5]; } console.log("own", t, q.l.length);
  t = ""; for (const x of shared) { t += x; deep(); } console.log("module", t, shared.length); word = "abc"; t = ""; for (const c of word) { t += c; turnShared(); } console.log("word", t, word);
  const w = new W(); const a = new T(1); a.kids = [new T(2), new T(3)]; w.cur = a; const go = (x: T): void => { w.cur = x; }; let n = 0; for (const k of w.cur!.kids) { n += k.n; go(k); } console.log("tree", n);
  const s = new Subs(); let fired = ""; s.subs.push(() => { fired += "a"; s.off(); }); s.subs.push(() => { fired += "b"; }); s.subs.push(() => { fired += "c"; }); s.fire(); console.log("subs", fired, s.subs.length);
  const slow = new Slow(); const p = slow.run(); await sleep(1); slow.l = [9]; console.log("awaits", await p, slow.l.length);
  const more = new More(); const r = more.run(); await sleep(1); more.added.push(3); console.log("added", await r, more.added.length);
}
main();
