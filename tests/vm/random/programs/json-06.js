// structuredClone: Error cloning, transfer list, and DataCloneError for non-cloneables.
const rootCause = new RangeError("bad index");
const err = new TypeError("outer fail", { cause: rootCause });
const clonedErr = structuredClone(err);

console.log("err:", clonedErr instanceof TypeError, clonedErr !== err, clonedErr.name, clonedErr.message);
console.log("cause:", clonedErr.cause instanceof RangeError, clonedErr.cause !== rootCause, clonedErr.cause.message);

for (const E of [Error, EvalError, RangeError, ReferenceError, SyntaxError, TypeError, URIError]) {
  const c = structuredClone(new E("msg-" + E.name));
  console.log("errType:", E.name, c instanceof E, c.message);
}

// Transferring an ArrayBuffer detaches the original
const ab = new ArrayBuffer(8);
const view = new Uint8Array(ab);
view.set([10, 20, 30, 40, 50, 60, 70, 80]);

const transferred = structuredClone({ data: view }, { transfer: [ab] });
console.log("orig-detached:", ab.byteLength, view.length);
console.log("new-data:", transferred.data.join(","), "len:", transferred.data.buffer.byteLength);

// Non-cloneable values throw
const bads = [
  ["fn", () => {}],
  ["sym", Symbol("x")],
  ["weakmap", new WeakMap()],
  ["weakset", new WeakSet()],
];
for (const [label, val] of bads) {
  try {
    structuredClone(val);
    console.log("bad-ok:", label);
  } catch (e) {
    console.log("bad-threw:", label, e instanceof Error);
  }
}

// Transferring an already-detached buffer throws
try {
  structuredClone({ ab }, { transfer: [ab] });
  console.log("retransfer:ok");
} catch (e) {
  console.log("retransfer-threw:", e instanceof Error);
}

// Transferring multiple buffers and preserving DataView slice
const ab2 = new ArrayBuffer(12);
const dv2 = new DataView(ab2, 4, 8);
dv2.setUint32(0, 0xdeadbeef, false);
dv2.setUint32(4, 0x12345678, true);
const clonedDv = structuredClone(dv2, { transfer: [ab2] });
console.log("dv-orig-detached:", ab2.byteLength);
console.log(
  "dv-cloned:",
  clonedDv.byteOffset,
  clonedDv.byteLength,
  clonedDv.getUint32(0, false).toString(16),
  clonedDv.getUint32(4, true).toString(16)
);
