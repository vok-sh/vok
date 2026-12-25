// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// Loops over a Map, a Set and a list that change while they run, at random: what is added is met, what is removed is not, and a key
// that is removed and set again is met again.
let seed: number = 7; const rnd = (n: number): number => { seed = (seed * 1103515245 + 12345) % 2147483648; return Math.floor(seed / 65536) % n; };
class Walks {
  map = new Map<number, number>(); keep = new Set<number>(); n = 0; out: string[] = [];
  change(k: number): void {
    for (let j = rnd(4); j > 0; j--) {
      const key = rnd(3) === 0 ? k : rnd(40); const act = rnd(40);
      if (act === 0) { this.map.clear(); this.keep.clear(); } else if (act < 20) { this.map.delete(key); this.keep.delete(key); }
      else if (this.n < 200) { this.map.set(key, this.n); this.keep.add(key); }
    }
  }
  run(way: number): string {
    if (way === 0) { for (const x of this.keep) { this.n++; this.out.push(`${x}`); this.change(x); if (this.n > 400) break; } }
    if (way === 1) { for (const [k, v] of this.map) { this.n++; this.out.push(`${k} ${v}`); this.change(k); if (this.n > 400) break; } }
    if (way === 2) { for (const k of this.map.keys()) { this.n++; this.out.push(`${k}`); this.change(k); if (this.n > 400) break; } }
    if (way === 3) { for (const v of this.map.values()) { this.n++; this.out.push(`${v}`); this.change(v); if (this.n > 400) break; } }
    if (way === 4) { for (const [k, v] of this.map.entries()) { this.n++; this.out.push(`${k} ${v}`); this.change(k); if (this.n > 400) break; } }
    if (way === 5) { for (const v of this.keep.values()) { this.n++; this.out.push(`${v}`); this.change(v); if (this.n > 400) break; } }
    return `${way}:${this.n}:${this.out.join(",")}|${[...this.map.keys()].join(",")}|${[...this.keep].join(",")}`;
  }
}
function local(): string {
  const set = new Set<number>(); const map = new Map<string, number>(); for (let i = 0; i < 5; i++) { set.add(i); map.set(`k${i}`, i); } const out: string[] = [];
  for (const x of set) { out.push(`${x}`); if (rnd(2) === 0) { set.delete(x); } if (set.size < 12 && rnd(3) > 0) { set.add(rnd(30)); } if (out.length > 60) break; }
  for (const [k, v] of map) { out.push(k); if (rnd(3) === 0) { map.delete(k); } if (map.size < 9) { map.set(`k${rnd(20)}`, v + 1); } if (out.length > 120) break; }
  return out.join(",") + "|" + set.size + "|" + map.size;
}
export function main(): void {
  for (let round = 0; round < 400; round++) {
    const w = new Walks(); for (let i = 0; i < rnd(20); i++) { w.map.set(i, i); w.keep.add(i); }
    console.log(w.run(round % 6)); if (round % 4 === 0) { console.log(local()); }
  }
  const todo = new Set<number>([1]); let met = 0;
  for (const x of todo) { todo.delete(x); met++; if (x < 100000) todo.add(x + 1); }
  console.log(met);
  const pairs: [number, number][] = [[1, 2]]; for (const [a, b] of pairs) { console.log(a, b); if (a < 4) { pairs.push([a + 1, b * 2]); } }
  const grid = new Map<string, number>([["a", 1], ["b", 2]]); let steps = 0;
  for (const [k] of grid) { for (const [j, v] of grid) { steps++; if (grid.size < 9) { grid.set(k + j, v); } } if (steps > 300) break; }
  console.log(steps, [...grid.keys()].join(","));
  const seen = new Set<number>([5]); function visit(x: number): void { if (x > 0) { seen.add(x - 1); } }
  let count = 0; for (const x of seen) { count += 1; visit(x); } console.log(count);
  const few = new Map<number, number>([[1, 1]]); const add = (x: number) => { if (x < 6) few.set(x + 1, x); };
  for (const [k, v] of few) add(k); for (const [k, v] of few) console.log(k, v);
  for (const [a, b] of few) for (const [c, d] of few) { if (c > 4 && c < 9) few.set(c + 1, a + b); }
  few.forEach((v, k) => { if (v > 5) few.delete(k); else few.set(k, v * 2); }); console.log([...few.values()].join());
  few.forEach((v, k) => { if (k < 14) { few.set(k + 3, v % 5); } if (k % 4 === 0) few.delete(k - 1); }); console.log([...few.keys()].join());
  const down = new Set<number>([20]); const lower = (x: number) => { if (x > 11) down.add(x - 2); };
  let sunk = 0; down.forEach((x) => { sunk += x; lower(x); down.delete(x + 2); }); console.log(sunk, down.size);
  const marks: Record<string, number> = {}; for (const key of ["b", "10", "9", "01", "0"]) marks[key] = key.length;
  console.log(Object.keys(marks).join(), Object.values(marks).join()); for (const [k, v] of Object.entries(marks)) console.log(k, v);
  const some = [1, NaN, 3]; let largest = 0; for (const x of some) largest = Math.max(largest, x);
  console.log(largest, Math.max(1, some[1]), Math.min(some[1], 1), Math.max(...some), Math.min(...some), Math.max(2, 3));
}
main();
