// Binary packet encoder/decoder with CRC-32 checksum using DataView & Uint8Array.
const CRC_TABLE = new Uint32Array(256);
for (let i = 0; i < 256; i++) {
  let c = i;
  for (let k = 0; k < 8; k++) {
    c = (c & 1) ? (0xedb88320 ^ (c >>> 1)) : (c >>> 1);
  }
  CRC_TABLE[i] = c >>> 0;
}

function crc32(bytes, start = 0, end = bytes.length) {
  let crc = 0xffffffff;
  for (let i = start; i < end; i++) {
    crc = CRC_TABLE[(crc ^ bytes[i]) & 0xff] ^ (crc >>> 8);
  }
  return (crc ^ 0xffffffff) >>> 0;
}

function encodePacket(version, flags, records) {
  // Calculate payload size: each record = 1B type + 2B len + payload bytes
  let payloadLen = 0;
  for (const r of records) payloadLen += 3 + r.data.length;

  const totalLen = 8 + payloadLen + 4; // 8B header + payload + 4B crc
  const buf = new ArrayBuffer(totalLen);
  const dv = new DataView(buf);
  const u8 = new Uint8Array(buf);

  dv.setUint16(0, 0x564b, false); // magic "VK"
  dv.setUint8(2, version);
  dv.setUint8(3, flags);
  dv.setUint32(4, payloadLen, false);

  let off = 8;
  for (const r of records) {
    dv.setUint8(off, r.type);
    dv.setUint16(off + 1, r.data.length, false);
    u8.set(r.data, off + 3);
    off += 3 + r.data.length;
  }

  const sum = crc32(u8, 0, off);
  dv.setUint32(off, sum, false);
  return u8;
}

function decodePacket(bytes) {
  const dv = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const magic = dv.getUint16(0, false);
  if (magic !== 0x564b) throw new Error("bad magic");
  const version = dv.getUint8(2);
  const flags = dv.getUint8(3);
  const payloadLen = dv.getUint32(4, false);
  const expectedCrc = dv.getUint32(8 + payloadLen, false);
  const actualCrc = crc32(bytes, 0, 8 + payloadLen);
  if (expectedCrc !== actualCrc) throw new Error("crc mismatch");

  const records = [];
  let off = 8;
  const end = 8 + payloadLen;
  while (off < end) {
    const type = dv.getUint8(off);
    const len = dv.getUint16(off + 1, false);
    const data = bytes.slice(off + 3, off + 3 + len);
    records.push({ type, data });
    off += 3 + len;
  }
  return { version, flags, crc: actualCrc.toString(16), records };
}

const pkt = encodePacket(2, 0x05, [
  { type: 1, data: new Uint8Array([10, 20, 30, 40]) },
  { type: 2, data: new Uint8Array([255, 0, 128]) },
  { type: 9, data: new Uint8Array([]) },
]);

console.log("pkt-len:", pkt.length);
const dec = decodePacket(pkt);
console.log("decoded:", dec.version, dec.flags, dec.crc, "recs:", dec.records.length);
for (const r of dec.records) {
  console.log("rec:", r.type, "[" + r.data.join(",") + "]");
}

// Corrupt one byte and verify CRC catches it
pkt[10] ^= 0x01;
try {
  decodePacket(pkt);
  console.log("corrupt:ok");
} catch (e) {
  console.log("corrupt:", e.message);
}
