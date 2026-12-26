// All TypedArray kinds: wrapping, clamping, float precision, BigInt64/BigUint64.
const i8 = new Int8Array([-129, -128, 0, 127, 128, 255, 256]);
const u8 = new Uint8Array([-1, 0, 128, 255, 256, 300]);
const u8c = new Uint8ClampedArray([-10, -0.5, 0, 0.5, 1.5, 2.5, 3.5, 255, 256, 999, NaN, Infinity, -Infinity]);
const i16 = new Int16Array([-32769, -32768, 32767, 32768]);
const u16 = new Uint16Array([-1, 0, 65535, 65536]);
const i32 = new Int32Array([-2147483649, -2147483648, 2147483647, 2147483648]);
const u32 = new Uint32Array([-1, 0, 4294967295, 4294967296]);

console.log("i8:", i8.join(","), "bpe:", Int8Array.BYTES_PER_ELEMENT);
console.log("u8:", u8.join(","), "bpe:", Uint8Array.BYTES_PER_ELEMENT);
console.log("u8c:", u8c.join(","), "bpe:", Uint8ClampedArray.BYTES_PER_ELEMENT);
console.log("i16:", i16.join(","), "bpe:", Int16Array.BYTES_PER_ELEMENT);
console.log("u16:", u16.join(","), "bpe:", Uint16Array.BYTES_PER_ELEMENT);
console.log("i32:", i32.join(","), "bpe:", Int32Array.BYTES_PER_ELEMENT);
console.log("u32:", u32.join(","), "bpe:", Uint32Array.BYTES_PER_ELEMENT);

const f32 = new Float32Array([0, -0, 1.5, Math.PI, 1e39, -1e39, NaN]);
const f64 = new Float64Array([0, -0, 1.5, Math.PI, 1e308, NaN]);
console.log("f32:", Array.from(f32, (v) => Object.is(v, -0) ? "-0" : v.toPrecision(6)).join(","));
console.log("f64:", Array.from(f64, (v) => Object.is(v, -0) ? "-0" : String(v)).join(","));

const bi64 = new BigInt64Array([0n, -1n, (1n << 63n) - 1n, -(1n << 63n), 1n << 63n]);
const bu64 = new BigUint64Array([0n, -1n, (1n << 64n) - 1n, 1n << 64n]);
console.log("bi64:", Array.from(bi64, (v) => v.toString()).join(","), "bpe:", BigInt64Array.BYTES_PER_ELEMENT);
console.log("bu64:", Array.from(bu64, (v) => v.toString()).join(","), "bpe:", BigUint64Array.BYTES_PER_ELEMENT);

// Metadata & tag
for (const a of [i8, u8, u8c, i16, u16, i32, u32, f32, f64, bi64, bu64]) {
  console.log("meta:", a[Symbol.toStringTag], a.length, a.byteOffset, a.byteLength);
}

// TypedArray.from and TypedArray.of
const fromArr = Uint16Array.from([1, 2, 3, 4], (x) => x * 10);
const ofArr = Int8Array.of(-5, 0, 5, 130);
console.log("from:", fromArr.join(","), "of:", ofArr.join(","));

// Special numeric conversions: NaN, Infinity, -Infinity, undefined, string -> integer TypedArrays
const convI32 = new Int32Array([NaN, Infinity, -Infinity, undefined, "42", "-7", true, false, null]);
console.log("convI32:", convI32.join(","));

// Uint8ClampedArray round-to-even ties (0.5 -> 0, 1.5 -> 2, 2.5 -> 2, 3.5 -> 4, 4.5 -> 4)
const ties = new Uint8ClampedArray([0.5, 1.5, 2.5, 3.5, 4.5, 5.5, 254.5, 255.5]);
console.log("ties:", ties.join(","));

// Out-of-bounds reads/writes return undefined / no-op
console.log("oob-read:", i8[-1], i8[100], i8[0]);
i8[100] = 55;
console.log("oob-len:", i8.length);

// BigInt mixing TypeError check
try {
  bi64[0] = 5;
  console.log("bi-num:ok");
} catch (e) {
  console.log("bi-num:", e instanceof TypeError);
}

// Iterating and spreading TypedArray
const spread = [...new Uint8Array([10, 20, 30])];
console.log("spread:", Array.isArray(spread), spread.join(","));
