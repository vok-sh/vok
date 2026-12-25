// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// `a || b` of values that may be absent, and a list pattern whose part a condition reads.
function f(xs: number[]): string { const [a] = xs; if (a) { return "yes"; } return "no"; }
function g(xs: number[]): boolean { const [a] = xs; return !a; }
function h(xs: number[]): number { const [a, b] = xs; return a || b || 7; }
function k(xs: string[]): string { const [a] = xs; return a ? a : "none"; }
console.log(f([]), g([]), h([]), k([]), f([0]), f([2]));
function hTwo(a?: number, b?: number): number { return a || b || 7; } console.log(hTwo(), hTwo(0, 2), hTwo(3), hTwo(0, 0)); function gTwo(a: number, b?: number): number | undefined { return a || b; } console.log(gTwo(0), gTwo(1), gTwo(0, 5)); function kTwo(a?: boolean, b?: boolean): boolean | undefined { return a || b; } console.log(kTwo(), kTwo(true), kTwo(false, true)); function nTwo(a: number, b: number): number { return a || b; } console.log(nTwo(0, 4), nTwo(NaN, 3)); let o: { x?: number } = {}; console.log(o.x || 5, (o.x ?? 0) || 6);