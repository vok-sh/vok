// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// A spread gives the null of a field, and skips one that is left out: `T | null`, `x?: T | null` and Partial.
type P = { a?: number | null; b: number }; type W = { a: number | null; b: number };
const p: P = { a: null, b: 2 }; const q: P = { b: 3 }; const o: P = { a: 4, b: 4 }; const base: P = { a: 9, b: 1 }; const w: W = { a: 9, b: 1 };
for (const x of [p, q, o]) { console.log(x.a === null, x.a === undefined, x.a !== null, x.a !== undefined, null === x.a, x.a ?? 7); }
for (const x of [p, q, o]) { const s = { ...base, ...x }; console.log(s.a === null, s.a ?? 7, s.b); const t = { ...w, ...x }; console.log(t.a === null, t.a ?? 7, t.b); const r: P = { a: 9, ...x }; console.log(r.a === null, r.a ?? 7); }
const pw: Partial<W> = { a: null }; const s = { ...w, ...pw }; console.log(s.a === null, s.b, pw.a === null, pw.a === undefined, pw.b === undefined); const pv: Partial<W> = { b: 5 }; const s2 = { ...w, ...pv }; console.log(s2.a, s2.b, pv.a === null, pv.a === undefined);
let k: W = { ...w }; if (pw.a !== undefined) { k.a = pw.a; } console.log(k.a === null); if (pv.a !== undefined) { k.a = pv.a; } console.log(k.a === null);
const pq: Partial<W> = { a: 3 }; if (pq.a) { console.log("yes"); } if (!pw.a) { console.log("no"); } console.log(pq.a ?? 0);
