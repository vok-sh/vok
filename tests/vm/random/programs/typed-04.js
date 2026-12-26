// TypedArray functional methods, search methods, and immutable ES2023 methods.
const a = new Int32Array([3, -1, 4, -1, 5, 9, -2, 6]);

const mapped = a.map((x) => x * 2);
console.log("map:", mapped instanceof Int32Array, mapped.join(","));

const filtered = a.filter((x) => x > 0);
console.log("filter:", filtered instanceof Int32Array, filtered.join(","));

console.log("reduce:", a.reduce((acc, x) => acc + x, 0));
console.log("reduceRight:", a.reduceRight((acc, x) => acc + ":" + x, "end"));

console.log("find:", a.find((x) => x > 4), "idx:", a.findIndex((x) => x > 4));
console.log("findLast:", a.findLast((x) => x < 0), "idx:", a.findLastIndex((x) => x < 0));
console.log("every:", a.every((x) => x > -10), a.every((x) => x > 0));
console.log("some:", a.some((x) => x === 9), a.some((x) => x === 99));

console.log("includes:", a.includes(-1), a.includes(-1, 4), a.includes(99));
console.log("indexOf:", a.indexOf(-1), a.indexOf(-1, 2), a.lastIndexOf(-1));

// NaN handling in includes vs indexOf
const floats = new Float64Array([1, NaN, -0, 2]);
console.log("nan-inc:", floats.includes(NaN), floats.indexOf(NaN), floats.includes(0));

// at()
console.log("at:", a.at(0), a.at(-1), a.at(-3), a.at(100));

// ES2023 non-mutating methods: with, toReversed, toSorted
const w = a.with(1, 100).with(-1, -100);
console.log("with:", w instanceof Int32Array, w.join(","));
console.log("orig-unchanged:", a.join(","));

const rev = a.toReversed();
console.log("toReversed:", rev.join(","));

const sorted = a.toSorted();
console.log("toSorted:", sorted.join(","));
const sortedDesc = a.toSorted((x, y) => y - x);
console.log("toSorted-desc:", sortedDesc.join(","));

// entries / keys / values
const kv = [];
for (const [i, v] of a.entries()) {
  if (i < 4) kv.push(i + "=" + v);
}
console.log("entries:", kv.join(","));

// keys() and values() iterators
console.log("keys:", [...a.keys()].join(","));
console.log("values:", [...a.values()].join(","));

// forEach with index and thisArg
const ctx = { mul: 3, out: [] };
a.forEach(function (v, idx) {
  if (idx < 3) this.out.push(v * this.mul);
}, ctx);
console.log("forEach:", ctx.out.join(","));

// reverse() mutates in place
const m = new Uint8Array([1, 2, 3, 4, 5]);
m.reverse();
console.log("reverse:", m.join(","));
