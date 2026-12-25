// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// A field that a condition proves to be there is its value: in `if`, `else`, `&&`, `||` and `?:`, by `x.f`, `!x.f` and a test for the
// word that its type is written with. What asks again (`x.f?.g`, `x.f ?? d`) may. The suite also runs it as the JavaScript of a module,
// without its last line.
type P = { s?: string | null; o?: { k: number } | null; n?: number; v: number[] | null; u: number | undefined };
function f(p: P): void {
    if (p.s != null) { console.log(p.s.length); }
    if (p.s) { console.log(p.s.toUpperCase(), p.s ?? "d", p.s?.length, p.s || "e", p.s!.length, `${p.s}`); }
    if (p.o) { const { k } = p.o; const copy = { ...p.o }; console.log(p.o.k, p.o?.k, k, copy.k, p.o ? 1 : 2); }
    console.log(p.n ? p.n + 1 : 0, p.o != null && p.o.k > 1, !p.s ? 0 : p.s.length, p.o?.k ?? 7, p.n || 9);
    if (!p.o || p.o.k < 2) { console.log("small"); } else { console.log(p.o.k * 2); }
    if (p.v === undefined) { console.log("never"); } else if (p.v === null) { console.log("null"); } else { console.log(p.v.join("+")); }
    if (p.u !== null) { console.log(p.u === undefined); }
    if (p.s !== null) { console.log(p.s === undefined); }
    if (p.s !== undefined) { console.log(p.s === null); }
}
type Events = { on?: (text: string) => void };
function send(to: Events): void { if (to.on) { to.on("x"); } to.on?.("y"); }
class Item { next: Item | null = null; v = 1; sum(): number { return this.next ? this.v + this.next.sum() : this.v; } }
function change(item: Item): void { if (item.next) { item.next.v = 5; item.next.v += 1; console.log(item.next.v); } }
// A null argument is no missing one.
const given = (v: number | null = 5): boolean => v === null;
class Named { of(v: string | null = "d"): string { return v ?? "null"; } }
type W = { a: number | null; b: number };
/** What a spread, the default of a pattern and the tests see of null. */
function empties(w: W, part: Partial<W>): void {
    const whole = { ...w, ...part }; const { a = 9 } = part; console.log(whole.a === null, whole.a ?? 0, a === null, part.a === null, part.a === undefined, part.a == null);
}
export function main(): void {
    f({ v: null, u: undefined }); f({ s: null, o: null, v: [], u: 1 }); f({ s: "ab", o: { k: 5 }, n: 3, v: [1, 2], u: undefined });
    send({}); send({ on: (text) => { console.log(text); } });
    const first = new Item(); first.next = new Item(); change(first); change(new Item()); console.log(first.sum());
    console.log(given(null), given(), new Named().of(), new Named().of(null));
    empties({ a: 7, b: 1 }, { a: null }); empties({ a: 7, b: 1 }, { b: 2 }); empties({ a: null, b: 1 }, { a: 3 });
}
main();
