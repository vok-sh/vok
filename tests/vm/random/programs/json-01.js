// JSON.stringify: replacers, spacing, toJSON, omission rules, boxed primitives.
const obj = {
  a: 1,
  b: -0,
  c: NaN,
  d: Infinity,
  e: undefined,
  f: function () {},
  g: Symbol("s"),
  arr: [1, undefined, function () {}, Symbol("x"), NaN, -0, null],
  boxed: [new Number(7), new String("hi"), new Boolean(false)],
};
console.log("basic:", JSON.stringify(obj));

// toJSON receives property key
const custom = {
  tag: "root",
  child: {
    val: 42,
    toJSON(key) {
      return `key=${key}:val=${this.val}`;
    },
  },
  list: [
    {
      toJSON(key) {
        return "idx=" + key;
      },
    },
  ],
};
console.log("toJSON:", JSON.stringify(custom));

// Replacer function
const replaced = JSON.stringify(
  { keep: 1, drop: 2, double: 5, nested: { double: 10, drop: 3 } },
  function (key, value) {
    if (key === "drop") return undefined;
    if (key === "double") return value * 2;
    return value;
  }
);
console.log("replacer-fn:", replaced);

// Replacer array allowlist (preserves order, ignores duplicates, coerces numbers)
const allow = JSON.stringify(
  { c: 3, a: 1, b: 2, 1: "one", nested: { a: 10, b: 20 } },
  ["b", 1, "a", "b", "nested"]
);
console.log("replacer-arr:", allow);

// Space clamping (number > 10 -> 10; string > 10 -> 10 chars; negative -> no indent)
const sample = { x: [1, 2], y: { z: 3 } };
console.log("space2:\n" + JSON.stringify(sample, null, 2));
console.log("space15-len:", JSON.stringify({ a: 1 }, null, 15).split("\n")[1].indexOf('"'));
console.log("spaceStr:\n" + JSON.stringify({ a: 1 }, null, ">>>"));
console.log("spaceLong:", JSON.stringify({ a: 1 }, null, "0123456789ABCDEF").split("\n")[1]);
console.log("spaceNeg:", JSON.stringify({ a: 1 }, null, -5));

// Top-level undefined / function / symbol returns undefined
console.log("top:", JSON.stringify(undefined), JSON.stringify(() => {}), JSON.stringify(Symbol()));
