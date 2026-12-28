// Exercises write barrier, JSON fast paths + epoch invalidation, dict probes, and TypedArray load/store.
const oldObjs = [];
for (let i = 0; i < 64; i++) oldObjs.push({ id: i, name: "item_" + i, nested: [i, i + 1] });
const raw = JSON.stringify(oldObjs);
const parsed = JSON.parse(raw);
if (parsed.length !== 64 || parsed[63].name !== "item_63" || parsed[63].nested[1] !== 64) {
    throw new Error("json roundtrip mismatch");
}
// Mutate old objects with fresh young objects to stress write barrier cards.
const m = new Map();
for (let i = 0; i < 64; i++) {
    oldObjs[i].extra = { tag: "t" + i, arr: [i * 2] };
    m.set("k" + i, oldObjs[i].extra);
}
if (m.get("k42").tag !== "t42" || oldObjs[42].extra.arr[0] !== 84) {
    throw new Error("write barrier or map mismatch");
}
// Verify Object.prototype.toJSON invalidates JSON.stringify fast path via S_EPOCH.
let seenToJson = 0;
Object.prototype.toJSON = function () { seenToJson++; return Array.isArray(this) ? this : (this.id ?? 0); };
const withToJson = JSON.stringify([{ id: 7 }, { id: 9 }]);
delete Object.prototype.toJSON;
if (withToJson !== "[7,9]" || seenToJson !== 3) {
    throw new Error("toJSON invalidation failed: " + withToJson + " " + seenToJson);
}
// TypedArray load/store across types and out-of-bounds.
const f64 = new Float64Array(16);
const i32 = new Int32Array(16);
for (let i = 0; i < 16; i++) { f64[i] = i * 1.5; i32[i] = i - 8; }
let sum = 0;
for (let i = 0; i < 16; i++) sum += f64[i] + i32[i];
if (f64[-1] !== undefined || f64[16] !== undefined || sum !== 172) {
    throw new Error("typed array mismatch: " + sum);
}
console.log("ok", parsed.length, m.size, withToJson, sum);
