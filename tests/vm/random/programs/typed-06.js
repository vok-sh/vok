// ArrayBuffer.slice, ArrayBuffer.isView, resizable ArrayBuffer, and transfer.
const ab = new ArrayBuffer(12);
const u8 = new Uint8Array(ab);
for (let i = 0; i < 12; i++) u8[i] = i * 10;

const abSlice = ab.slice(2, 8);
console.log("slice:", new Uint8Array(abSlice).join(","), "len:", abSlice.byteLength);
const abNeg = ab.slice(-4, -1);
console.log("slice-neg:", new Uint8Array(abNeg).join(","));

// ArrayBuffer.isView
console.log(
  "isView:",
  ArrayBuffer.isView(u8),
  ArrayBuffer.isView(new DataView(ab)),
  ArrayBuffer.isView(ab),
  ArrayBuffer.isView([1, 2]),
  ArrayBuffer.isView(null)
);

// Resizable ArrayBuffer (ES2024)
const rab = new ArrayBuffer(8, { maxByteLength: 32 });
console.log("rab-init:", rab.byteLength, rab.maxByteLength, rab.resizable);
const tracker = new Uint32Array(rab);
const fixed = new Uint32Array(rab, 0, 2);
tracker[0] = 111;
tracker[1] = 222;
console.log("before-grow:", tracker.length, fixed.length, tracker.join(","));

rab.resize(16);
tracker[2] = 333;
tracker[3] = 444;
console.log("after-grow:", rab.byteLength, tracker.length, fixed.length, tracker.join(","));

rab.resize(4);
console.log("after-shrink:", rab.byteLength, tracker.length, tracker.join(","), "fixed-len:", fixed.length);

// Out-of-bounds resize throws RangeError
try {
  rab.resize(64);
  console.log("rab-oob:ok");
} catch (e) {
  console.log("rab-oob:", e instanceof RangeError);
}

// ArrayBuffer.prototype.transfer
if (typeof ab.transfer === "function") {
  const moved = ab.transfer(16);
  console.log("transfer:", ab.detached, ab.byteLength, moved.detached, moved.byteLength);
  console.log("moved-bytes:", new Uint8Array(moved).join(","));
  console.log("old-view-len:", u8.length);
  // transferToFixedLength on a resizable buffer
  if (typeof rab.transferToFixedLength === "function") {
    const fixedBuf = rab.transferToFixedLength(8);
    console.log("fixedTransfer:", rab.detached, fixedBuf.resizable, fixedBuf.byteLength);
  }
} else {
  console.log("transfer:missing");
}

// Slice on empty or inverted bounds returns 0-length buffer
const zero1 = new ArrayBuffer(8).slice(5, 2);
const zero2 = new ArrayBuffer(0).slice(0, 0);
console.log("zero-slices:", zero1.byteLength, zero2.byteLength);
