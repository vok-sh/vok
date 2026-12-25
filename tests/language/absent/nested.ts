// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// A const read from `x?: T | null` narrows as in TypeScript: by each word, in either order, by both at once and by its truth.
type P = { a?: number[] | null; s?: string | null; r?: { k: number; v: number[] | null } | null; n?: number | null; b?: boolean | null };
type Q = Partial<{ a: number[] | null; b: number }>;
function words(p: P): string { const x = p.a; return x === undefined ? "undefined" : x === null ? "null" : x.join("+"); }
function other(p: P): string { const x = p.a; if (x === null) { return "null"; } if (x === undefined) { return "undefined"; } return `${x.length} ${x[0]}`; }
function half(p: P): void { const x = p.n; if (x !== undefined) { console.log("there", x, x === undefined, x === null); } if (x !== null) { console.log("not null", x, x === undefined); } }
function both(p: P): void {
    const { a, n } = p; if (a != null) { console.log(a.map((y) => y + 1)); } else { console.log("none", a); }
    if (n !== null && n !== undefined) { console.log(n + 1); } if (a === undefined || a === null) { console.log("empty", a); } else { console.log(a[1]); }
}
function truth(p: P): void {
    const { a, s, b, n, r } = p; if (a) { console.log(a.length); } if (!s) { console.log("no text", s); } else { console.log(s.toUpperCase()); }
    console.log(b ? "yes" : "no", n ? n * 2 : -1, r?.k, r?.v?.length); if (r) { console.log(r.k); } const size = (): number => a ? a.length : -1; console.log(size());
}
function equal(p: P): void { const { n, r, s } = p; console.log(p.n === 2, n === 2, 2 !== n, r?.k === 0, p.r?.k === 1, s === "ab", p.s !== "", new Map<string, number>().get("a") === 1); if (r?.k === 0) { console.log("zero"); } }
const full: P = { a: [1, 2], s: "ab", r: { k: 0, v: [1] }, n: 2, b: true }; const nulls: P = { a: null, s: null, r: null, n: null, b: null };
for (const p of [full, nulls, {}, { a: [], s: "", r: { k: 1, v: null }, n: 0, b: false }] as P[]) { console.log(words(p), other(p)); half(p); both(p); truth(p); equal(p); }
const q: Q = { a: [1, 2], b: 2 }; const { a } = q; console.log(a === undefined ? "undefined" : a === null ? "null" : a.join("+"));
