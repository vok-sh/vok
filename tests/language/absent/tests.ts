// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// `=== null` and `=== undefined` ask for the word that the type is written with, `== null` for both.
type R = { n: number | null; u: number | undefined; o?: number; s: { k: string } | null }; const r: R = { n: null, u: undefined, s: null }; const f: R = { n: 1, u: 2, o: 3, s: { k: "k" } };
for (const x of [r, f]) { console.log(x.n === undefined, x.n === null, x.n !== undefined, x.u === null, x.u === undefined, x.o === null, x.o !== null, x.o === undefined, x.s === undefined, x.s === null, x.n == undefined, x.u == null, x.o != null); }
function a(v: number | null): boolean { return v === undefined; } function b(v?: number): boolean { return v !== null; } function c(): number | null { calls += 1; return null; } let calls = 0; function d(): string | undefined { return undefined; }
console.log(a(null), b(), c() === undefined, c() === null, c() !== undefined, d() === null, d() === undefined, calls);
const v = r.n; const w = f.o; console.log(v === undefined, v === null, w === null, w === undefined); let t: number | null = null; console.log(t === undefined, t === null); t = 5; console.log(t === null);
console.log([r, f].filter((x) => x.n !== undefined).length, [r, f].find((x) => x.n === null) === r, [f].find((x) => x.n === null) === undefined);
function nar(f: R, e: C): void { if (f.s !== null) { console.log(f.s.k); } if (f.n !== null && f.n > 0) { console.log(f.n + 1); } if (f.u !== undefined) { console.log(f.u + 1); } if (e.left !== null) { console.log(e.left.v); } } 
class C { left: C | null = null; right?: C; v = 1; } const e = new C(); console.log(e.left === null, e.left === undefined, e.right === undefined, e.right === null); e.left = new C(); nar(f, e); nar(r, new C());
type P = { a?: number | null }; const p: P = { a: null }; const q: P = {}; console.log(p.a == null, q.a == null, p.a != null, q.a != undefined, p.a === null, q.a === null, p.a === undefined);
