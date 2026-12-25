// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// JSON writes null for a field that holds null, and leaves out one that holds undefined, in an object with no named type too: alone, in
// another one, in a list, a tuple and a Record, and after JSON.parse.
type S = { count: number; tag: string | null; at?: number };
type W = { rows: { v: number | null; w?: string }[]; k: string };
type D = { n: number | null; in: { m: string | null; o?: number | null } };
function none(): string | null { return null; }
function lost(): number | undefined { return undefined; }

export function main(): void {
  const s: S = { count: 1, tag: null }; const k = { t: s.tag, s }; console.log(JSON.stringify(k), JSON.stringify(s), JSON.stringify([s, s]), JSON.stringify([k, k]));
  const w: W = { rows: [{ v: null }, { v: 2, w: "x" }], k: "k" }; console.log(JSON.stringify(w), JSON.stringify(w, null, 2), JSON.stringify(w.rows));
  const r: Record<string, { v: string | null }> = { b: { v: none() }, a: { v: "q" } }; console.log(JSON.stringify(r), JSON.stringify({ r }));
  const t: [number, { v: string | null }] = [1, { v: null }]; console.log(JSON.stringify(t));
  console.log(JSON.stringify({ x: none(), y: { z: none(), u: lost() } }), JSON.stringify({ u: lost() }));
  const d: D = { n: null, in: { m: null, o: null } }; const e: D = { n: null, in: { m: null } }; console.log(JSON.stringify([d, e]), JSON.stringify(JSON.parse(JSON.stringify(d)) as D));
  const back = JSON.parse('{"rows":[{"v":null},{"v":1}],"k":"p"}') as W; console.log(JSON.stringify(back), back.rows[0].v === null, back.rows.length);
  const rows = [s, s].map((x) => ({ tag: x.tag, n: x.count })); console.log(JSON.stringify(rows), JSON.stringify({ rows })); console.log(k.t, w.rows[0].v, { t: none() });
}
main();
