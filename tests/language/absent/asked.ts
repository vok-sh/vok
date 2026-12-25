// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// What `?.` and a call give of a field `x?: T | null` is asked for null and for undefined, and is read once.
type E = { x?: string | null; y: number | null; r?: { z?: number | null } | null };
class A { e?: E = { x: null, y: null }; f: E | null = null; }
let calls = 0; function next(): E { calls += 1; return { x: null, y: null }; } function pick(o: E | undefined): E | undefined { calls += 1; return o; }
export function main(): void {
    const l: E[] = [{ x: null, y: null, r: { z: null } }, { y: 1 }, { x: "a", y: 2, r: null }]; const m = new Map<string, E>(); m.set("n", l[0]!); m.set("u", l[1]!); m.set("a", l[2]!); const a = new A();
    for (const i of [0, 1, 2, 3]) { console.log(i, l.at(i)?.x == null, l.at(i)?.x != null, l.at(i)?.y == null, l.at(i)?.r == null, l.at(i)?.r?.z == null, l.at(i)?.r?.z != null, l.at(i)?.x ?? "none", l.at(i)?.y ?? -1); }
    for (const k of ["n", "u", "a", "q"]) { console.log(k, m.get(k)?.x == null, m.get(k)?.x === null, m.get(k)?.x === undefined, m.get(k)?.x != null, null == m.get(k)?.x, m.get(k)?.x == undefined); }
    console.log(l.find(e => e.y === null)?.x == null, a.e?.x == null, a.e?.x === null, a.e?.x === undefined, a.f?.x == null, a.f?.x === undefined);
    const o = JSON.parse('{"x":null,"y":1}') as E | undefined; console.log(o?.x == null, o?.x === null, o?.x === undefined, o?.x != null);
    if (l.at(0)?.x) { console.log("text"); } else { console.log("no text"); }
    const c = l.at(0)?.x; console.log(c == null, c === null, c === undefined);
    console.log(l.map(e => e.r?.z == null).join());
    console.log(next().x === null, next().x !== null, next().x == null, next().x === undefined, calls);
    const e: E = { x: null, y: 1 }; console.log(pick(e)?.x == null, pick(e)?.x === null, pick(undefined)?.x === null, pick(e)?.x === undefined, pick(e)?.x !== null, calls);
    if (pick(e)?.x == null && pick({ y: 2 })?.x == null) { console.log("both", calls); }
    const t = pick(e)?.x == null ? "none" : "some"; console.log(t, !(pick(e)?.x != null), calls);
}
main();
