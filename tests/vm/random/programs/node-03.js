// console.log / util.inspect formatting of nested values, collections, and edge cases.
console.log("primitives:", undefined, null, true, false, 0, -0, NaN, Infinity, -Infinity, 42n, "hi");

const nested = {
  a: 1,
  b: "two",
  c: [1, 2, 3],
  d: {
    level1: {
      level2: {
        level3: { deep: true },
      },
    },
  },
};
console.log(nested);

// Cyclic reference
const cyc = { name: "node" };
cyc.self = cyc;
console.log(cyc);

// Sparse array
const sparse = new Array(5);
sparse[1] = "a";
sparse[3] = "b";
console.log(sparse);

// Map and Set
const m = new Map([
  ["k1", { v: 1 }],
  [2, [10, 20]],
  [NaN, "nan"],
]);
const s = new Set([1, "two", null, undefined]);
console.log(m);
console.log(s);

// Date and RegExp
console.log(new Date(Date.UTC(2026, 0, 15, 12, 30, 0)), /abc\d+/gi);

// TypedArray and Buffer
console.log(new Uint8Array([1, 2, 3, 255]));
console.log(new Int32Array([-1, 0, 1]));

// Symbol and Object with Symbol key
const sym = Symbol("mySym");
console.log(sym);
console.log({ normal: 1, [sym]: "symVal" });

// Function & class formatting
function namedFn(x) { return x; }
class Widget {}
console.log(namedFn, Widget);

// printf-style format specifiers in console.log
console.log("fmt: %s %d %i %f %j %%", "ok", 42, 3.9, 1.5, { a: 1 });
console.log("extra:", "a=%d", 10, "tail", 20);

// Empty collections and null-prototype object
const nullProto = Object.create(null);
nullProto.x = 1;
nullProto.y = "two";
console.log(nullProto, new Map(), new Set(), [], {});
