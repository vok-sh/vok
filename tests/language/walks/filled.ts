// A place that may be empty holds a value after code gives it one, or tests it and leaves: a local, a variable of the module, a field. Code between
// that empties it again is seen.
let c: string | null = null; let n: number | null = null; let made = 0;
function clear(): void { c = null; }
function name(): string { if (c === null) { c = "a"; made += 1; } return c; }
function size(): number { if (!c) { c = "ab"; } return c.length; }
function first(): string { if (c !== null) { return c; } c = "z"; return c; }
function count(): number { if (n === null) { n = 0; } return n + 1; }
function short(): string { c ??= "q"; return c; }
function emptied(): string | null { if (c === null) { c = "a"; } clear(); return c; }
function asked(): boolean { c = "a"; clear(); return c === null; }
function other(): string { c = "a"; clear(); return c ?? "none"; }
function tested(): string { c = "a"; clear(); if (c) { return "there"; } return "gone"; }
class Held {
    text: string | null = null; list: number[] | null = null; n: number | null = null;
    clear(): void { this.text = null; }
    get(): string { if (this.text === null) { this.text = "t"; } return this.text; }
    items(): number { if (this.list !== null) { return this.list.length; } this.list = [1, 2]; return this.list.length; }
    emptied(): string | null { if (this.text === null) { this.text = "a"; } this.clear(); return this.text; }
    shown(o: Held): string { this.n = 1; o.n = null; return `${this.n}`; }
}
function loop(k: number): string { let v: string | null = null; for (let i = 0; i < k; i++) { if (v === null) { v = "a"; } else { v = null; } } return v ?? "none"; }
function one(b: boolean): string | null { let v: string | null = null; if (b) { v = "a"; } return v; }
function both(b: boolean): string { let v: string | null = null; if (b) { v = "a"; } else { v = "b"; } return v; }
function early(b: boolean): string { let v: string | null = null; if (v === null) { if (b) { return "early"; } v = "z"; } return v; }
function ended(b: boolean): string | null { let v: string | null = null; while (true) { if (b) { break; } v = "a"; break; } return v; }
const m = new Map<string, number[]>();
function grouped(k: string): number[] { let l = m.get(k); if (!l) { l = [k.length]; m.set(k, l); } return l; }
type W = { a?: number | null };
function kinds(w: W): void {
    if (w.a !== undefined) { console.log(w.a, `${w.a}`, String(w.a)); }
    if (w.a !== null) { console.log(w.a, `${w.a}`); }
    if (w.a) { console.log(w.a, `${w.a}`, w.a + 1); }
}
export function main(): void {
    console.log(name(), name(), made); clear(); console.log(size(), size()); clear(); console.log(first(), first()); console.log(count(), count());
    clear(); console.log(short(), short()); clear(); console.log(emptied(), asked(), other(), tested());
    const h = new Held(); console.log(h.get(), h.get(), h.items(), h.items(), h.emptied(), h.shown(h), h.shown(new Held()));
    console.log(loop(0), loop(1), loop(2), one(true), one(false), both(true), both(false), early(true), early(false), ended(true), ended(false));
    console.log(grouped("a"), grouped("a"), m.size); kinds({}); kinds({ a: null }); kinds({ a: 3 });
}
main();
