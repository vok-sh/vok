// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// Trees and lists as TypeScript programs write them: a class field named `value`, `while (at)`, `if (n.next)` and what ends their narrowing.
class T { value: number; left: T | undefined; right: T | undefined; constructor(v: number) { this.value = v; this.left = undefined; this.right = undefined; }
    insert(v: number): void { if (v < this.value) { if (this.left) { this.left.insert(v); } else { this.left = new T(v); } } else { if (this.right) { this.right.insert(v); } else { this.right = new T(v); } } }
    sum(): number { return this.value + (this.left ? this.left.sum() : 0) + (this.right ? this.right.sum() : 0); }
    depth(): number { return 1 + Math.max(this.left ? this.left.depth() : 0, this.right ? this.right.depth() : 0); }
    has(v: number): boolean { let at: T | undefined = this; while (at) { if (at.value === v) { return true; } at = v < at.value ? at.left : at.right; } return false; }
}
class L { value: number; next: L | undefined; constructor(v: number, n?: L) { this.value = v; this.next = n; } }
function middle(h: L): number { let slow: L | undefined = h; let fast: L | undefined = h; while (fast && fast.next) { slow = slow!.next; fast = fast.next.next; } return slow!.value; }
function reverse(h: L): L { let prev: L | undefined = undefined; let at: L | undefined = h; while (at) { const next: L | undefined = at.next; at.next = prev; prev = at; at = next; } return prev!; }
function drop(h: L, v: number): void { let at: L = h; while (at.next) { if (at.next.value === v) { at.next = at.next.next; } else { at = at.next; } } }
function show(h: L): string { let s = ""; for (let at: L | undefined = h; at; at = at.next) { s += `${at.value} `; } return s; }
type R = { n?: number; s?: string; o?: { k: number } };
function r1(r: R): number { if (r.n) { return r.n + 1; } return 0; }
function r2(r: R): string { if (r.s && r.s.length > 2) { return r.s.toUpperCase(); } return "-"; }
function r3(r: R): number { return r.o ? r.o.k : -1; }
function r4(r: R): number { let t = 0; let i = 0; while (r.o && i < 3) { t += r.o.k; i++; } return t; }
function lose(x: L): string { let t = ""; let at: L | undefined = x; while (at) { if (at.value === 3) { at = undefined; t += "end"; continue; } t += String(at.value); at = at.next; } return t; }
function twice(x: L): number { let at: L | undefined = x; let c = 0; do { c += at ? at.value : 100; at = at ? at.next : undefined; } while (at && c < 50); return c; }
const t = new T(5); for (const v of [3, 8, 1, 4, 9]) { t.insert(v); } console.log(t.sum(), t.depth(), t.has(4), t.has(7));
let h = new L(1, new L(2, new L(3, new L(4)))); console.log(middle(h), show(h)); h = reverse(h); console.log(show(h)); drop(h, 2); console.log(show(h), lose(h), twice(h));
console.log(r1({ n: 2 }), r1({ n: 0 }), r1({}), r2({ s: "abc" }), r2({ s: "" }), r3({ o: { k: 4 } }), r3({}), r4({ o: { k: 2 } }));
function k_b(y: L | undefined, k: number): number { let x = y; if (x) { for (let i = 0; i < 2; i++) { if (i === k) { x = undefined; break; } } return x ? x.value : -1; } return -2; }
function k_d(y: L | undefined, k: number): number { let x = y; if (x) { if (k === 1) { x = undefined; return 7; } return x.value; } return -2; }
function k_e(x: L): number { let n = 0; while (x.next) { if (n > 3) { x.next = undefined; n += 100; continue; } n += x.next.value; } return n; }
function k_f(y: L | undefined): number { let x = y; let n = 0; while (x) { const g = (): number => 1; n += g() + x.value; if (n > 5) { x = undefined; } else { x = x.next; } } return n; }
function k_g(y: L | undefined, k: number): number { let x = y; let n = 0; while (x) { for (let i = 0; i < 3; i++) { if (i === k) { x = undefined; continue; } n += x ? 1 : 10; } if (!x) { break; } n += x.value; x = x.next; } return n; }
const l = () => new L(1, new L(2, new L(3))); console.log(k_b(l(), 0), k_b(l(), 5), k_d(l(), 1), k_d(l(), 0), k_e(l()), k_f(l()), k_g(l(), 1), k_g(l(), 7));
