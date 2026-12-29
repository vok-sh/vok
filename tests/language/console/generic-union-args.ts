// Generic call and constructor type arguments accept union types, object types after `|`/`(`/`[`/`=>`, and literal unions.
function id<T>(x: T): T { return x; }

const m1 = new Map<string, string | null>([["a", "x"], ["b", null]]);
const m2 = new Map<string, null | { n: number }>([["k", { n: 7 }], ["z", null]]);
const m2e = new Map<string, null | { n: number }>();
const m3 = new Map<string, 'a' | 'b'>([["k", 'a']]);
const m3e = new Map<string, 'a' | 'b'>();
const m4 = new Map<string, [{ n: number }, string]>([["p", [{ n: 3 }, "q"]]]);
const s1 = new Set<string | undefined>(["p", undefined, "p", "q", "r", "s", "t", "u", "v", "w", undefined]);
console.log(m1.get("a"), m1.get("b"), m2.get("k")?.n, m2.get("z"), m2e.size);
console.log(m3.get("k"), m3e.size, m4.get("p")?.[0].n, s1.size, s1.has(undefined), s1.has("p"), id<string | null>(null) ?? "none", id<string | null>("hi"));
console.log(id<({ n: number } | null)>({ n: 9 })?.n, id<() => { n: number }>(() => ({ n: 5 }))().n);
let tag = "a";
if (tag < "z") { tag = "ok"; }
const cmpOr = (-1 < 0 || 0 > (9 - 1));
const arrCmp = [tag < "z"].length > (0);
const bitA: number = 0;
const bitB: number = 2;
const bitOne: number = 1;
const bitZero: number = 0;
if (1 > (0)) { console.log(tag, (1 < 2 ? bitOne : bitZero) | (3 > (2) ? bitB : bitZero), bitA < (bitB | bitOne) && 1 > (0), cmpOr, arrCmp); }
