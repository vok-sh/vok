// DataView endianness, unaligned access, BigInt64, Float32/64, and bounds checks.
const buf = new ArrayBuffer(32);
const dv = new DataView(buf);

dv.setInt8(0, -42);
dv.setUint8(1, 200);
dv.setInt16(2, -12345, false); // big-endian
dv.setInt16(4, -12345, true);  // little-endian
dv.setUint32(6, 0x12345678, false);
dv.setUint32(10, 0x12345678, true);
dv.setFloat32(14, 3.5, false);
dv.setFloat64(18, -123.456789, true);

console.log("i8/u8:", dv.getInt8(0), dv.getUint8(1));
console.log("i16 BE/LE:", dv.getInt16(2, false), dv.getInt16(4, true));
console.log("i16 swap:", dv.getUint16(2, true).toString(16), dv.getUint16(4, false).toString(16));
console.log("u32 BE/LE:", dv.getUint32(6, false).toString(16), dv.getUint32(10, true).toString(16));
console.log("u32 raw:", Array.from(new Uint8Array(buf, 6, 8), (b) => b.toString(16).padStart(2, "0")).join(" "));
console.log("f32:", dv.getFloat32(14, false));
console.log("f64:", dv.getFloat64(18, true));

// BigInt64 / BigUint64 at unaligned offset
const buf2 = new ArrayBuffer(20);
const dv2 = new DataView(buf2, 3, 16);
dv2.setBigInt64(0, -0x0102030405060708n, false);
dv2.setBigUint64(8, 0xfedcba9876543210n, true);
console.log("bi64:", dv2.getBigInt64(0, false).toString(16));
console.log("bu64:", dv2.getBigUint64(8, true).toString(16));
console.log("dv2-meta:", dv2.byteOffset, dv2.byteLength, dv2.buffer === buf2);

// Bounds errors
for (const [label, fn] of [
  ["neg-off", () => dv.getUint8(-1)],
  ["oob-u8", () => dv.getUint8(32)],
  ["oob-u32", () => dv.getUint32(29)],
  ["oob-f64", () => dv.getFloat64(25)],
  ["oob-set", () => dv.setInt16(31, 1)],
  ["bad-ctor", () => new DataView(buf, 30, 5)],
]) {
  try {
    fn();
    console.log(label, "ok");
  } catch (e) {
    console.log(label, e instanceof RangeError);
  }
}

// Float32/Float64 special values: -0, Infinity, -Infinity, NaN
const fbuf = new ArrayBuffer(24);
const fdv = new DataView(fbuf);
fdv.setFloat32(0, -0, true);
fdv.setFloat32(4, Infinity, false);
fdv.setFloat64(8, -Infinity, true);
fdv.setFloat64(16, NaN, false);
console.log("f-neg0:", Object.is(fdv.getFloat32(0, true), -0));
console.log("f-inf:", fdv.getFloat32(4, false), fdv.getFloat64(8, true));
console.log("f-nan:", Number.isNaN(fdv.getFloat64(16, false)));

// DataView default endianness is big-endian
const ebuf = new ArrayBuffer(4);
const edv = new DataView(ebuf);
edv.setUint32(0, 0x01020304);
console.log("def-be:", Array.from(new Uint8Array(ebuf)).join(","), edv.getUint32(0).toString(16));
