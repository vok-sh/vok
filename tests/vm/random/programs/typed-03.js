// Shared ArrayBuffer aliasing, subarray, slice, overlapping set, copyWithin, fill.
const buf = new ArrayBuffer(16);
const u8 = new Uint8Array(buf);
for (let i = 0; i < 16; i++) u8[i] = i + 1;

// subarray shares memory; slice copies memory
const sub = u8.subarray(4, 12);
const slc = u8.slice(4, 12);
sub[0] = 99;
slc[1] = 88;
console.log("u8-after:", u8.join(","));
console.log("sub:", sub.join(","), "off:", sub.byteOffset, "same:", sub.buffer === buf);
console.log("slc:", slc.join(","), "off:", slc.byteOffset, "same:", slc.buffer === buf);

// Negative indices on subarray and slice
console.log("sub-neg:", u8.subarray(-4, -1).join(","));
console.log("slc-neg:", u8.slice(-5, -2).join(","));

// Overlapping set within the same buffer (both directions)
const a = new Uint8Array([1, 2, 3, 4, 5, 6, 7, 8]);
a.set(a.subarray(0, 5), 2);
console.log("overlap-fwd:", a.join(","));

const b = new Uint8Array([1, 2, 3, 4, 5, 6, 7, 8]);
b.set(b.subarray(3, 8), 1);
console.log("overlap-bwd:", b.join(","));

// Cross-type set on overlapping buffer
const shared = new ArrayBuffer(16);
const i32 = new Int32Array(shared);
i32.set([10, 20, 30, 40]);
const i16 = new Int16Array(shared);
i16.set(i32, 2);
console.log("cross-set:", i16.join(","));

// copyWithin (positive, negative, overlapping)
const c = new Int32Array([10, 20, 30, 40, 50, 60]);
c.copyWithin(1, 3, 6);
console.log("cw1:", c.join(","));
c.copyWithin(-2, 0, 2);
console.log("cw2:", c.join(","));

// fill
const f = new Uint16Array(6);
f.fill(7);
f.fill(42, 2, 5);
f.fill(99, -2);
console.log("fill:", f.join(","));

// set out of range throws RangeError
try {
  new Uint8Array(3).set([1, 2, 3, 4]);
  console.log("set-oob:ok");
} catch (e) {
  console.log("set-oob:", e instanceof RangeError);
}

// Chained subarray offsets accumulate properly
const s1 = u8.subarray(2, 14);
const s2 = s1.subarray(3, 9);
console.log("chained:", s2.byteOffset, s2.length, s2.join(","));

// set from plain array with offset
const dst = new Int16Array(6);
dst.set([100, -200, 300], 2);
console.log("set-plain:", dst.join(","));
