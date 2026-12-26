// Canonical JSON serializer and typed envelope codec (Date, Map, Set, BigInt, Uint8Array).
function canonicalStringify(val) {
  if (val === null || typeof val !== "object") {
    return JSON.stringify(val);
  }
  if (Array.isArray(val)) {
    return "[" + val.map((x) => (x === undefined ? "null" : canonicalStringify(x))).join(",") + "]";
  }
  const keys = Object.keys(val).sort();
  const parts = [];
  for (const k of keys) {
    if (val[k] === undefined) continue;
    parts.push(JSON.stringify(k) + ":" + canonicalStringify(val[k]));
  }
  return "{" + parts.join(",") + "}";
}

console.log("canon1:", canonicalStringify({ z: 1, a: { d: 4, b: 2 }, m: [3, { y: 1, x: 2 }] }));
console.log("canon2:", canonicalStringify({ a: { b: 2, d: 4 }, m: [3, { x: 2, y: 1 }], z: 1 }));

function encodeEnvelope(value) {
  return JSON.stringify(value, function (k, v) {
    const raw = this[k];
    if (raw instanceof Date) return { __t: "Date", v: raw.toISOString() };
    if (v instanceof Map) return { __t: "Map", v: Array.from(v.entries()) };
    if (v instanceof Set) return { __t: "Set", v: Array.from(v.values()) };
    if (typeof v === "bigint") return { __t: "BigInt", v: v.toString() };
    if (v instanceof Uint8Array) return { __t: "U8", v: Array.from(v) };
    return v;
  });
}

function decodeEnvelope(text) {
  return JSON.parse(text, function (_, v) {
    if (v && typeof v === "object" && !Array.isArray(v) && typeof v.__t === "string") {
      if (v.__t === "Date") return new Date(v.v);
      if (v.__t === "Map") return new Map(v.v);
      if (v.__t === "Set") return new Set(v.v);
      if (v.__t === "BigInt") return BigInt(v.v);
      if (v.__t === "U8") return new Uint8Array(v.v);
    }
    return v;
  });
}

const payload = {
  when: new Date(Date.UTC(2026, 3, 10, 8, 0, 0)),
  counts: new Map([["alpha", 10n], ["beta", 20n]]),
  tags: new Set(["v1", "stable"]),
  bytes: new Uint8Array([1, 2, 254, 255]),
};

const wire = encodeEnvelope(payload);
console.log("wire:", wire);
const decoded = decodeEnvelope(wire);
console.log("rt-date:", decoded.when instanceof Date, decoded.when.toISOString());
console.log("rt-map:", decoded.counts instanceof Map, decoded.counts.get("alpha") + decoded.counts.get("beta"));
console.log("rt-set:", decoded.tags instanceof Set, [...decoded.tags].join(","));
console.log("rt-u8:", decoded.bytes instanceof Uint8Array, decoded.bytes.join(","));

// Round-trip stability check on nested envelope
const nested = { list: [payload.counts, payload.tags], meta: { ok: true, count: 42n } };
const wire2 = encodeEnvelope(nested);
const dec2 = decodeEnvelope(wire2);
console.log("nested-eq:", wire2 === encodeEnvelope(dec2), dec2.meta.count === 42n);
