// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// A comparator gives a number in each form a program writes it: returned from a name, by another function, by a method, for a list of records.
type R = { n: number; s: string; o?: number };
function byN(a: R, b: R): number { return a.n - b.n; }
class Order { static by(a: R, b: R): number { return a.n - b.n; } static by2(a: number, b: number): number { return a - b; } }
function sorted<T>(xs: T[], by: (a: T, b: T) => number): T[] { return [...xs].sort(by); } function sorted2<T>(xs: T[], by: (a: T, b: T) => number): T[] { return [...xs].sort((a, b) => by(a, b)); } function sorted3<T>(xs: T[], by: (a: T, b: T) => number): T[] { return xs.toSorted((a, b) => { const r = by(a, b); return r; }); }
export function main(): void {
    const rs: R[] = [{ n: 3, s: "c" }, { n: 1, s: "aaa", o: 2 }, { n: 2, s: "bb", o: 1 }];
    const show = (r: R[]) => r.map(x => x.n).join();
    const desc = (a: R, b: R): number => b.n - a.n;
    const plain = (a: R, b: R) => b.n - a.n;
    const table: Record<string, number> = { a: 3, b: 1, c: 2 };
    const order = new Map<string, number>([["a", 3], ["b", 1], ["c", 2]]);
    console.log("1", show([...rs].sort(byN)), show([...rs].sort((a, b) => byN(a, b))), show([...rs].sort(desc)), show([...rs].sort(plain)));
    console.log("2", show([...rs].sort((a, b) => { const d = a.n - b.n; return d; })), show([...rs].sort((a, b) => { let d = a.n - b.n; if (d === 0) { d = a.s.length - b.s.length; } return d; })));
    console.log("3", show([...rs].sort((a, b) => { const c = a.s.localeCompare(b.s); return c; })), show([...rs].sort((a, b) => { const c = a.s.localeCompare(b.s); if (c !== 0) { return c; } return 0; })));
    console.log("4", show([...rs].sort((a, b) => (a.o ?? 0) - (b.o ?? 0))), show([...rs].sort((a, b) => Math.sign(a.n - b.n))));
    console.log("5", ["a", "b", "c"].sort((x, y) => (table[x] ?? 0) - (table[y] ?? 0)).join(), ["a", "b", "c"].sort((x, y) => { const p = order.get(x)!; const q = order.get(y)!; return p < q ? -1 : p > q ? 1 : 0; }).join());
    console.log("6", show(rs.toSorted((a, b) => { const x = a.n; const y = b.n; const r = x - y; return r; })), show([...rs].sort((a, b) => a.n * 1 + -b.n)), show([...rs].sort((a, b) => Math.max(-1, Math.min(1, a.n - b.n)))));
    console.log("7", [0.5, 0.2, 0.9, 0.4].sort((a, b) => { const d = a - b; return d; }).join(), show([...rs].sort((a, b) => { if (a.n === b.n) { return 0; } const up = a.n > b.n; const r = up ? 1 : -1; return r; })));
    console.log("8", show([...rs].sort((a, b) => { switch (a.n) { case 3: { const z = 1; return z; } default: { const d = a.n - b.n; return d; } } })), show([...rs].sort((a, b) => (a.n - b.n) / 2)), show([...rs].sort((a, b) => Math.trunc(a.n - b.n))));
    const sign = -1; console.log("9", show([...rs].sort((a, b) => sign * (a.n - b.n))), show([...rs].sort((a, b) => (a.n - b.n) * sign)), show([...rs].sort((a, b) => { const v = byN(a, b); return v * sign; })));
    console.log("10", show(sorted(rs, byN)), show(sorted2(rs, byN)), show(sorted3(rs, byN)), show(sorted(rs, (a, b) => b.n - a.n)));
    console.log("11", [3, 1, 2].sort(Order.by2).join(), [3, 1, 0, 2].filter(x => { const d = x; return d; }).join(), [3, 1, 2].findIndex(x => { const d = x - 3; return d; }));
    console.log("12", rs.toSorted((a, b) => { if (a.n < b.n) { return -1; } return 1; }).map(r => r.n).join(), rs.toSorted((a: R, b: R): number => a.n - b.n).map(r => r.n).join());
    console.log("13", rs.toSorted((a, b): number => { if (a.n > b.n) { return -1; } return a.n < b.n ? 1 : 0; }).map(r => r.n).join(), rs.toSorted((a: R, b: R): number => { const d = a.n - b.n; return d; }).map(r => r.n).join());
}
main();
