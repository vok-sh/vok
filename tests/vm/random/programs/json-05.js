// structuredClone of built-ins: Date, RegExp, Map, Set, ArrayBuffer, TypedArray, DataView.
const d = new Date(Date.UTC(2026, 5, 15, 12, 30, 0));
const d2 = structuredClone(d);
d2.setUTCFullYear(2030);
console.log("date:", d.toISOString(), d2.toISOString(), d2 instanceof Date);

const re = /foo(\d+)/gi;
re.lastIndex = 7;
const re2 = structuredClone(re);
console.log("regexp:", re2 instanceof RegExp, re2.source, re2.flags, re2.lastIndex);

const m = new Map([
  ["a", { x: 1 }],
  [2, [10, 20]],
]);
m.set("self", m);
const m2 = structuredClone(m);
m2.get("a").x = 999;
console.log("map:", m2 instanceof Map, m2.size, m.get("a").x, m2.get("a").x, m2.get("self") === m2);

const s = new Set([1, "two", { k: 3 }]);
const s2 = structuredClone(s);
console.log("set:", s2 instanceof Set, s2.size, s2.has(1), s2.has("two"));

// Multiple views sharing one ArrayBuffer keep sharing after clone
const ab = new ArrayBuffer(16);
const u8 = new Uint8Array(ab);
for (let i = 0; i < 16; i++) u8[i] = i + 1;
const sub = new Uint8Array(ab, 4, 6);
const dv = new DataView(ab, 2, 8);

const bundle = structuredClone({ u8, sub, dv });
bundle.sub[0] = 200;
console.log("shared-buf:", bundle.u8.buffer === bundle.sub.buffer, bundle.u8.buffer === bundle.dv.buffer);
console.log("isolated-buf:", u8[4], bundle.u8[4], bundle.sub[0], bundle.dv.getUint8(2));
console.log("offsets:", bundle.sub.byteOffset, bundle.sub.length, bundle.dv.byteOffset, bundle.dv.byteLength);

// Boxed primitives
const boxed = structuredClone({
  n: new Number(42),
  s: new String("abc"),
  b: new Boolean(true),
});
console.log(
  "boxed:",
  boxed.n instanceof Number, boxed.n.valueOf(),
  boxed.s instanceof String, boxed.s.valueOf(),
  boxed.b instanceof Boolean, boxed.b.valueOf()
);

// TypedArray kinds and BigInt64Array cloning
const f64 = new Float64Array([1.5, -0, NaN, Infinity]);
const bi64 = new BigInt64Array([-10n, 0n, 10n]);
const typedClone = structuredClone({ f64, bi64 });
typedClone.f64[0] = 99.5;
typedClone.bi64[0] = 999n;
console.log("f64-orig:", f64[0], "clone:", typedClone.f64[0], Object.is(typedClone.f64[1], -0), Number.isNaN(typedClone.f64[2]));
console.log("bi64-orig:", bi64[0].toString(), "clone:", typedClone.bi64[0].toString());

// Error cloning preserves name and message
const err = new TypeError("bad input");
const errClone = structuredClone(err);
console.log("err:", errClone instanceof TypeError, errClone.name, errClone.message);
