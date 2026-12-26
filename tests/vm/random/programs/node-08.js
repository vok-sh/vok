// Node Buffer: encodings, concat, compare, copy, search, binary read/write, swap.
const b1 = Buffer.from("Hello, 世界!", "utf8");
console.log("len:", b1.length, "utf8:", b1.toString("utf8"));
console.log("hex:", b1.toString("hex"));
console.log("b64:", b1.toString("base64"));
console.log("b64url:", b1.toString("base64url"));

// Round-trip encodings
const fromHex = Buffer.from(b1.toString("hex"), "hex");
const fromB64 = Buffer.from(b1.toString("base64"), "base64");
console.log("rt-eq:", b1.equals(fromHex), b1.equals(fromB64));

// alloc, fill, concat, compare
const z = Buffer.alloc(6);
const filled = Buffer.alloc(6, "ab");
console.log("alloc:", z.toString("hex"), filled.toString("utf8"));

const cat = Buffer.concat([Buffer.from("foo"), Buffer.from("-"), Buffer.from("bar")]);
console.log("concat:", cat.toString("utf8"), "trunc:", Buffer.concat([Buffer.from("abcd"), Buffer.from("efgh")], 6).toString("utf8"));

console.log(
  "compare:",
  Buffer.compare(Buffer.from("abc"), Buffer.from("abd")),
  Buffer.compare(Buffer.from("abc"), Buffer.from("abc")),
  Buffer.compare(Buffer.from("abd"), Buffer.from("abc"))
);

// copy, subarray, indexOf, includes
const dst = Buffer.alloc(10, 0x2e); // '.'
Buffer.from("12345").copy(dst, 2, 1, 4);
console.log("copy:", dst.toString("utf8"));
console.log("indexOf:", cat.indexOf("bar"), cat.indexOf("-"), cat.includes("foo"), cat.includes("xyz"));

// Integer read/write BE and LE
const bin = Buffer.alloc(24);
bin.writeUInt8(200, 0);
bin.writeInt8(-42, 1);
bin.writeUInt16BE(0x1234, 2);
bin.writeUInt16LE(0x1234, 4);
bin.writeInt32BE(-100000, 6);
bin.writeInt32LE(-100000, 10);
bin.writeFloatBE(2.5, 14);
bin.writeDoubleLE(-12.75, 16);

console.log(
  "nums:",
  bin.readUInt8(0),
  bin.readInt8(1),
  bin.readUInt16BE(2).toString(16),
  bin.readUInt16LE(4).toString(16),
  bin.readInt32BE(6),
  bin.readInt32LE(10),
  bin.readFloatBE(14),
  bin.readDoubleLE(16)
);

// swap16 and swap32
const sw = Buffer.from([0x01, 0x02, 0x03, 0x04]);
sw.swap16();
console.log("swap16:", sw.toString("hex"));
sw.swap32();
console.log("swap32:", sw.toString("hex"));
console.log("byteLength:", Buffer.byteLength("Hello, 世界!", "utf8"), Buffer.isBuffer(sw));
