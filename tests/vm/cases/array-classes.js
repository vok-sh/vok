// The array methods, Array.from and Array.of make an array of the class they are called on.
class L extends Array { sum() { return this.reduce((a, b) => a + b, 0); } }
const l = L.from([3, 1, 2]); const kind = (x) => `${x.constructor.name}:${x instanceof L}:${x.length}:${[...x]}`;
console.log(kind(l), kind(L.of(7)), kind(L.of(7, 8)), kind(L.from("ab")), kind(L.from({ length: 2 }, (_, i) => i)));
console.log(kind(l.map((x) => x * 2)), kind(l.filter((x) => x > 1)), kind(l.slice(1)), kind(l.concat([4], 5)), kind(l.splice(0, 1)), kind(l), kind(L.of([1], [2]).flat()), kind(l.flatMap((x) => [x, x])));
console.log(kind(l.toSorted()), kind(l.toReversed()), kind(l.with(0, 9)), kind(l.toSpliced(0, 1)), kind(l.sort()), kind(l.reverse()), kind(l.fill(1)), kind(l.copyWithin(0, 1)));
class M extends Array { static get [Symbol.species]() { return Array; } } console.log(M.of(1, 2).map((x) => x).constructor.name, M.of(1).constructor.name);
class N extends Array { constructor(...a) { super(...a); this.tag = "n"; } } console.log(N.from([1, 2]).tag, N.of(1, 2).map(String).tag, N.of(1, 2).slice().length);
const q = [1, 2]; q.constructor = { [Symbol.species]: function (n) { this.made = n; } }; const r = q.map((x) => x + 1); console.log(r.made, r[0], r[1], Array.isArray(r)); q.constructor = undefined; console.log(q.map((x) => x).constructor === Array); q.constructor = 3; try { q.map((x) => x); } catch (e) { console.log(e.name, e.message); }
const log = []; function* g() { try { log.push("a"); yield 1; log.push("b"); yield 2; } finally { log.push("end"); } } Array.from(g(), (x) => { log.push("m" + x); return x; }); try { Array.from(g(), () => { throw new Error("no"); }); } catch (e) { log.push(e.message); } console.log(log.join());
console.log(Array.from([1, 2], function (x) { return this.k + x; }, { k: 5 }).join(), Array.from.call(Object, [1, 2]), Array.of.call(null, 1).length, Array.from({ length: "2", 0: "x" }), Array.from(new Map([[1, 2]])), Array.from("a😀"), Array.from([1, , 3])); for (const bad of [null, undefined]) { try { Array.from(bad); } catch (e) { console.log(e.name); } } try { Array.from([1], 3); } catch (e) { console.log(e.name, e.message); } console.log(Array.from(5), Array.from(true));
for (let i = 0; i < 3000; i++) { if (!(l.map((x) => x) instanceof L) || !(l.filter(() => true) instanceof L)) { console.log("bad"); break; } } console.log(l.sum());
