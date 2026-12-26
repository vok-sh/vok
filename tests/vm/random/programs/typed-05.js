// TypedArray.prototype.sort: numeric order, -0/+0/NaN/Infinity, stability, BigInt.
const nums = new Float64Array([NaN, 10, -0, 2, -Infinity, 0, -5, Infinity, NaN, 1]);
nums.sort();
console.log(
  "f64-sort:",
  Array.from(nums, (v) => (Object.is(v, -0) ? "-0" : String(v))).join(",")
);

const ints = new Int32Array([100, 2, 10, -20, 0, -3, 1]);
ints.sort();
console.log("i32-sort:", ints.join(","));

// Custom comparator on Uint16Array (reverse by last digit, then stable)
const u16 = new Uint16Array([21, 13, 31, 42, 11, 22, 33]);
u16.sort((a, b) => (a % 10) - (b % 10));
console.log("u16-stable:", u16.join(","));

// BigInt64Array and BigUint64Array default and custom sort
const bi = new BigInt64Array([100n, -50n, 0n, 1n << 60n, -(1n << 60n), 2n]);
bi.sort();
console.log("bi64-sort:", Array.from(bi, (v) => v.toString()).join(","));

const bu = new BigUint64Array([10n, 2n, 1n << 63n, 0n, 100n]);
bu.sort((a, b) => (a < b ? 1 : a > b ? -1 : 0));
console.log("bu64-desc:", Array.from(bu, (v) => v.toString()).join(","));

// Float32Array sort with -0 and NaN
const f32 = new Float32Array([0, -0, NaN, -1.5, 1.5, -0, 0]);
f32.sort();
console.log(
  "f32-sort:",
  Array.from(f32, (v) => (Object.is(v, -0) ? "-0" : String(v))).join(",")
);

// Sorting a subarray only mutates the subarray slice in the backing buffer
const backing = new Int16Array([9, 8, 7, 6, 5, 4, 3, 2]);
backing.subarray(2, 6).sort();
console.log("sub-sort:", backing.join(","));

// Invalid comparator throws TypeError
try {
  new Uint8Array([3, 1, 2]).sort(123);
  console.log("bad-cmp:ok");
} catch (e) {
  console.log("bad-cmp:", e instanceof TypeError);
}

// Empty and single-element typed arrays
console.log("empty:", new Int32Array(0).sort().length);
console.log("single:", new Int32Array([42]).sort().join(","));

// Int8Array negative/positive sort (numeric, not lexicographical)
const i8 = new Int8Array([-100, -2, -10, 0, 10, 2, 100]);
i8.sort();
console.log("i8-sort:", i8.join(","));

// Comparator returning non-number (NaN / string)
const u8 = new Uint8Array([4, 2, 5, 1, 3]);
u8.sort((a, b) => (a > b ? "1" : a < b ? "-1" : "0"));
console.log("u8-str-cmp:", u8.join(","));
