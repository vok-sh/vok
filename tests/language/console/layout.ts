interface T { a: number; f?: string }
interface U { a: number; f: string | undefined }
interface Deep { v: number; kids: Deep[] }
class P { x = 1; name = "it's"; }
class Empty {}
class Box<V> { v: V; constructor(v: V) { this.v = v; } }
class Hold { p: P; list: P[] = []; m: Map<string, P> = new Map<string, P>(); constructor(p: P) { this.p = p; this.list.push(p); this.m.set("k", p); } }
const t: T = { a: 1 };
console.log(t);
const u: U = { a: 1, f: undefined };
console.log(u);
console.log(new P());
console.log(new Empty());
console.log(new Box<number>(5), new Box<P>(new P()));
console.log(new Hold(new P()));
console.log([1, 2, 3, 4, 5, 6, 7]);
const d: Deep = { v: 1, kids: [{ v: 2, kids: [{ v: 3, kids: [{ v: 4, kids: [] }] }] }] };
console.log(d);
console.log("esc", ["a\x1bb", "tab\t\x0b\x7f\u0085é", "q\"'", "q\"'`", "한글", "back\\s"]);
const m = new Map<string, T>([["k", { a: 1 }], ["j", { a: 2, f: "x" }]]);
console.log(m, m.get("k"), m.get("zz"));
console.log(1e21, true);
console.log(new Set([1, 2]));
console.log(["apple", "banana", "cherry", "dragonfruit", "elderberry", "fig", "grape", "honeydew"]);
const long = { name: "a long enough name for a line", address: "another long enough text", count: 12345, more: "x" };
console.log(long, "after");
console.log([[1, 2], [3, 4]], [t, t]);
const many: number[] = []; for (let i = 0; i < 130; i++) many.push(i * 7 % 50 - 10);
console.log(many);
console.log(many.map((n) => `n${n}`), many.map((n) => n / 8), many.map((n) => n % 2 === 0));
interface In { list: number[]; text: string }
const inner: In = { list: many.slice(0, 30), text: "line one\nline two is here\nand a third one that is long enough for it" };
const nest: { inner: In } = { inner };
console.log(nest);
console.log(["가나다", "라마", "바", "사아자차", "카", "타파하", "é", "👍🏽", "x"]);
const deep: number[][][][] = [[[[1, 2], [3]]], [[[4]]], [], [[]]];
console.log(deep);
const rows: T[] = []; for (let i = 0; i < 9; i++) rows.push({ a: i, f: i % 2 === 1 ? "odd" : undefined });
console.log(rows.map((r) => r.a), many.length);
console.log(new Map<number, number[]>([[1, many.slice(0, 8)], [2, []]]));
