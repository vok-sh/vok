// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// The empty value of a place with no written type is what its value says: a field of an object with no type, an item, an awaited
// result, what a Map or a list lacks, a cast, a choice and `a?.b`.
type T = { a: string | null; o?: string }; type R = { a: string; c: number | null };
function none(): number | null { return null; }
function lost(): number | undefined { return undefined; }
async function later(): Promise<string | null> { return null; }
function first(t?: T): { k: string | null } { return { k: t?.a ?? null }; }
function either(t?: T): string { const v = t?.a ?? null; return v === null ? "null" : v; }
function text(v: { a: string; c: number | null }): string { return JSON.stringify(v); }

const v = { a: 1, c: null as number | null, d: "x" as string | null }; console.log(Object.keys(v), JSON.stringify(v), v, v.c === null, v.c === undefined);
const x = { a: 1, m: none(), u: lost() }; console.log(Object.keys(x), JSON.stringify(x), x, x.m === undefined, x.u === null);
let m: number | null = null; const w = { a: 1, m }; console.log(Object.keys(w), JSON.stringify(w), w); m = 3; console.log(m);
const r: R = { a: "r", c: 5 }; const t = { ...r, c: null as number | null }; console.log(Object.keys(t), JSON.stringify(t), t, text(t), text({ a: "s", c: none() }));
const deep = { n: null as { k: number } | null, i: { z: null as string | null } }; console.log(JSON.stringify(deep), deep, Object.keys(deep.i));

const items: (string | null)[] = [null, "a"]; const item = items[0];
console.log(items[0] === undefined, items[0] === null, items[1] === null, items[0], `${items[0]}`, item);
for (const one of items) { console.log(one === undefined, one === null, one); }
const calls = [none(), none()]; console.log(calls[1], calls[0] === undefined, calls);
const cast = null as number | null; const gone = undefined as number | undefined; console.log(cast, cast === undefined, gone, gone === null);

const map = new Map<string, number>(); const got = map.get("a") ?? null;
console.log(map.get("a") === undefined, map.get("a") === null, [1].find((n) => n > 1) === null, got, got === undefined, map.get("b") ?? null, JSON.stringify({ got }));
console.log({ s: none() ?? undefined }, (none() ?? undefined) ?? "z");
const p: { p?: T } = {}; const chain = p.p?.o; console.log(chain, chain === null, { k: p.p?.o }, p.p?.a == null, p.p?.a ?? "d", first(), first({ a: "z" }), either(), either({ a: null }));

const waited = await later(); console.log(waited, waited === undefined, waited === null, JSON.stringify({ r: await later() }));
