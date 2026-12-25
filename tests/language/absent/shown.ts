// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// An empty value is shown, and written as JSON, by the word that its type is written with: in place, by an alias, or by the const it is read from.
type Maybe = number | null; type Either = Maybe | undefined;
type P = { x?: number | null; b: number }; type M = { x: Maybe; b: number }; type L = { x?: string[] | null; b: number };
class C { v?: string | null; w: string | null = null; m: Maybe = null; }
function none(): Maybe { return null; }
for (const p of [{ x: null, b: 1 }, { b: 2 }, { x: 3, b: 3 }] as P[]) { console.log(p, p.x, `${p.x}`, JSON.stringify(p)); }
for (const l of [{ x: null, b: 1 }, { b: 2 }, { x: ["a"], b: 3 }] as L[]) { console.log(l, l.x); }
const m: M = { x: null, b: 1 }; const e = m.x; const again = e; const t: Maybe = null; const u: Either = undefined;
console.log(m, m.x, e, `${again}`, t, u, none(), `${none()}`, JSON.stringify(m), e === undefined, none() === null);
const c = new C(); console.log(c.v, c.w, c.m); c.v = null; console.log(c.v, `${c.v}`, c);
