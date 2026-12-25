// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// Arrays, Map and Set as TypeScript has them: the index and the list in a callback, sort() and join() with no argument, an empty
// item in join, NaN as a key, forEach of a Map and a Set, and a loop that meets what it adds.
const xs = [10, 20, 10, 5];
console.log(xs.filter((x, i, all) => all.indexOf(x) === i).join());
console.log(xs.map((x, i, all) => x * i + all.length).join(" "), xs.some((x, i) => x === 20 && i === 1), xs.every((x, i) => x > i));
console.log(xs.find((x, i) => i > 1 && x > 5), xs.findIndex((x, i) => i > 0 && x === 10), xs.flatMap((x, i) => [x, i]).join());
console.log(xs.reduce((sum, x, i) => sum + x * i, 0), [1.5, 2].reduce((a, b) => a + b));
const prices: { price: number }[] = [{ price: 1.5 }, { price: 2 }];
console.log(prices.reduce((sum, x) => sum + x.price, 0));
console.log([3, 1, 10, 2].sort().join(), ["b", "a", "\u{1f600}", "\uff5e"].toSorted().join(""), [3, 1, 10, 2].sort((a, b) => a - b).join());
const holes: (string | undefined)[] = ["a", undefined, "b"];
console.log(holes.join("-"), [1, 2].join(), [true, false].join("/"));
const odd = new Map<number, string>([[NaN, "nan"], [0, "zero"]]);
odd.set(NaN, "again"); console.log(odd.get(NaN), odd.has(NaN), odd.size, odd.get(-0), new Set<number>([NaN, NaN, 1]).size, odd.delete(NaN), odd.size);
console.log(Math.sign(-3), Math.sign(0), Math.sign(2.5), Math.sign(NaN), Math.clz32(1), Math.fround(0.1) === 0.1);
new Map([["a", 1], ["b", 2]]).forEach((v, k) => console.log(k, v));
new Set(["x"]).forEach((v, again) => console.log(v, again));
// A forEach meets what its callback adds, also through a function and after return, and not what it removes.
const walked = new Map<number, number>([[1, 1], [2, 2], [3, 3]]); let turns = 0;
walked.forEach((v, k) => { turns += 1; if (k === 2) { walked.delete(3); } if (k < 2) { walked.set(k + 8, v); } });
console.log(turns, [...walked.keys()].join());
const reach = new Set<number>([1]); function grow(v: number): void { if (v < 6) { reach.add(v + 1); } }
function reachAll(): void { return reach.forEach((v) => { turns += 1; grow(v); }); }
reachAll(); console.log(turns, reach.size);
class Bag {
    items = new Set<number>([1]);
    seen = 0;
    grow(v: number): void { if (v < 4) { this.items.add(v + 1); } }
    go(): void { this.items.forEach((v) => { this.seen += 1; this.grow(v); }); }
}
const bag = new Bag(); bag.go(); console.log(bag.seen, bag.items.size);
const m = new Map<string, number>([["a", 1]]);
for (const [k, v] of m) if (v < 4) m.set(k + v, v + 1);
console.log(m.size, [...m.keys()].join());
m.set("n" + m.size, m.size); console.log(m.get("n4"));
for (const k of m.keys()) { if (m.size < 8) { m.set(k + "x", 0); } }
for (const v of m.values()) { if (m.size < 10) { m.set("v" + m.size, v); } }
for (const [k, v] of m.entries()) { if (m.size < 12) { m.set(k + "z", v); } }
console.log([...m.keys()].join());
const list = [3]; for (const i of list.keys()) { if (list[i] > 0) { list.push(list[i] - 1); } }
for (const [i, x] of list.entries()) { if (i < 1) { list.push(x + 6); } }
console.log(list.join());
const seen = new Set<number>([5]); function visit(x: number): void { if (x > 0) { seen.add(x - 1); } }
let met = 0; for (const x of seen) { met += 1; visit(x); } console.log(met);
class Graph {
    links = new Map<string, string[]>([["a", ["b", "c"]], ["b", ["d"]], ["c", ["d"]], ["d", []]]); reached = new Set<string>();
    from(start: string): string {
        this.reached.add(start);
        for (const at of this.reached) { for (const to of this.links.get(at) ?? []) { this.reached.add(to); } }
        return [...this.reached].join("");
    }
}
console.log(new Graph().from("a"));
// The integer keys of a record come first, the smallest first; "01", "-1" and 2^32 - 1 are no integer keys.
const marks: Record<string, number> = {};
for (const key of ["b", "10", "9", "01", "-1", "4294967295", "4294967294", "0", "a"]) { marks[key] = key.length; }
console.log(Object.keys(marks).join(), Object.values(marks).join());
for (const [key, value] of Object.entries(marks)) { console.log(key, value); }
const byNumber: Record<number, string> = {}; byNumber[3] = "c"; byNumber[1] = "a";
console.log(Object.keys(byNumber).join(), Object.values(byNumber).join());
class Named { n = 1; }
const kept = new Named(); console.log([new Named(), kept].indexOf(kept), [kept].includes(new Named()));
// NaN of either number is the result of Math.max and Math.min; a 0 that is written is more than -0.
const odd1: number = NaN; const low = [-1.5].map((x) => x * 0)[0]; const some = [1, NaN, 3];
let largest = 0; for (const x of some) { largest = Math.max(largest, x); }
console.log(largest, Math.max(1, odd1), Math.max(odd1, 1), Math.min(odd1, 1), Math.min(1, odd1), Math.max(1, 2, odd1), Math.min(1, odd1, 0));
console.log(Math.max(...some), Math.min(...some), some.reduce((a, b) => Math.max(a, b), 0), Math.max(2, 3), Math.min(1.5, 2), Math.max(1.5, 2));
console.log(1 / low, 1 / Math.max(0, low), 1 / Math.max(low, 0), 1 / Math.min(0, low), 1 / Math.min(low, 0));
