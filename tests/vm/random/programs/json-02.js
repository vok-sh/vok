// JSON.stringify edge cases: cycles, BigInt, lone surrogates, escapes, Proxy.
// Circular object & array
const cycObj = { a: 1 };
cycObj.self = cycObj;
try {
  JSON.stringify(cycObj);
  console.log("cycObj:ok");
} catch (e) {
  console.log("cycObj:", e instanceof TypeError);
}

const cycArr = [1, 2];
cycArr.push(cycArr);
try {
  JSON.stringify(cycArr);
  console.log("cycArr:ok");
} catch (e) {
  console.log("cycArr:", e instanceof TypeError);
}

// Shared non-circular reference is allowed
const shared = { k: "v" };
console.log("shared:", JSON.stringify({ a: shared, b: shared }));

// BigInt throws TypeError unless toJSON or replacer converts it
try {
  JSON.stringify({ n: 123n });
  console.log("bigint:ok");
} catch (e) {
  console.log("bigint:", e instanceof TypeError);
}

console.log(
  "bigint-replacer:",
  JSON.stringify({ n: 12345678901234567890n }, (_, v) =>
    typeof v === "bigint" ? v.toString() + "n" : v
  )
);

// Control characters and quotes escaping
const ctrl = 'a"b\\c\bd\fe\nf\rg\th\x00i\x1fj';
console.log("ctrl:", JSON.stringify(ctrl));

// Well-formed JSON.stringify escapes lone surrogates (ES2019)
console.log("lone-high:", JSON.stringify("\uD800"));
console.log("lone-low:", JSON.stringify("\uDC00"));
console.log("pair:", JSON.stringify("\uD83D\uDE80"));
console.log("mixed:", JSON.stringify("a\uD800b\uD83D\uDE00c\uDFFFd"));

// Proxy with ownKeys and getOwnPropertyDescriptor
const p = new Proxy({ a: 1, b: 2, c: 3 }, {
  ownKeys() {
    return ["c", "a"];
  },
  getOwnPropertyDescriptor(t, k) {
    return Reflect.getOwnPropertyDescriptor(t, k);
  },
  get(t, k, r) {
    if (k === "toJSON") return undefined;
    return Reflect.get(t, k, r) * 10;
  },
});
console.log("proxy:", JSON.stringify(p));

// Sparse array serializes holes as null
const sparse = new Array(4);
sparse[1] = "x";
sparse[3] = "y";
console.log("sparse:", JSON.stringify(sparse));
