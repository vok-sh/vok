// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// The default of a pattern stands for undefined, not for null.
type P = { a?: number | null; b: number | null; c?: number; d: number | undefined; s?: string }; const p: P = { a: null, b: null, d: undefined }; const q: P = { a: 1, b: 2, c: 3, d: 4, s: "s" }; const e: P = { b: 5, d: undefined };
for (const x of [p, q, e]) { const { a = 9, b = 8, c = 7, d = 6, s = "none" } = x; console.log(a === null, a === undefined, a, a ?? "n", b === null, b ?? 0, c, d, s); }
function f({ b = 3, c = 4 }: P): number { return (b ?? 100) + c; } console.log(f(p), f(q), f(e));
function g(v: number | null = 5): boolean { return v === null; } console.log(g(null), g(), g(1));
const [m = 1, n = 2] = [4]; console.log(m, n); const xs: (number | null)[] = [null, 3]; const [y = 7, z = 8, w = 9] = xs; console.log(y === null, y, z, w);
const us: (number | undefined)[] = [1, undefined, 0]; const [u0 = 10, u1 = 20, u2 = 30, u3 = 40] = us; console.log(u0, u1, u2, u3);
const arr = [[1, undefined], [undefined, 4]] as (number | undefined)[][]; for (const [x0 = 8, x1 = 9] of arr) { console.log(x0, x1); }
const arrN = [[1, null], [null, 4]] as (number | null)[][]; for (const [y0 = 8, y1 = 9] of arrN) { console.log(y0 === null, y0, y1 === null, y1); }
function pU([a = 8, b = 9]: (number | undefined)[]): void { console.log(a, b); } pU([undefined, 2]);
function pN([a = 8, b = 9]: (number | null)[]): void { console.log(a === null, a, b); } pN([null, 2]);
function getU(): (number | undefined)[] { return [undefined, 2]; } const [cu0 = 8, cu1 = 9] = getU(); console.log(cu0, cu1);
function getN(): (number | null)[] { return [null, 2]; } const [cn0 = 8, cn1 = 9] = getN(); console.log(cn0 === null, cn0, cn1);
type Lists = { u: (number | undefined)[]; n: (number | null)[] }; const lists: Lists = { u: [undefined, 2], n: [null, 2] };
const [fu0 = 8, fu1 = 9] = lists.u; const [fn0 = 8, fn1 = 9] = lists.n; console.log(fu0, fu1, fn0 === null, fn0, fn1);
const mU: Map<string, number | undefined> = new Map(); mU.set("a", undefined); mU.set("b", 2);
for (const [k, v = 9] of mU) { console.log(k, v); }
const mN: Map<string, number | null> = new Map(); mN.set("a", null); mN.set("b", 2);
for (const [k, v = 9] of mN) { console.log(k, v === null, v); }
console.log(Math.round(-0.1), Math.round(-0.5), -0, `${-0}`, String(-0));
console.log("%s", -0);
