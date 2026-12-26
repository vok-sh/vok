// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// The default of a pattern stands for undefined, not for null.
type P = { a?: number | null; b: number | null; c?: number; d: number | undefined; s?: string }; const p: P = { a: null, b: null, d: undefined }; const q: P = { a: 1, b: 2, c: 3, d: 4, s: "s" }; const e: P = { b: 5, d: undefined };
for (const x of [p, q, e]) { const { a = 9, b = 8, c = 7, d = 6, s = "none" } = x; console.log(a === null, a === undefined, a, a ?? "n", b === null, b ?? 0, c, d, s); }
function f({ b = 3, c = 4 }: P): number { return (b ?? 100) + c; } console.log(f(p), f(q), f(e));
function g(v: number | null = 5): boolean { return v === null; } console.log(g(null), g(), g(1));
const [m = 1, n = 2] = [4]; console.log(m, n); const xs: (number | null)[] = [null, 3]; const [y = 7, z = 8, w = 9] = xs; console.log(y === null, y, z, w);
const us: (number | undefined)[] = [1, undefined, 0]; const [u0 = 10, u1 = 20, u2 = 30, u3 = 40] = us; console.log(u0, u1, u2, u3);
