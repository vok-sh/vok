// Object rest/spread semantics: own enumerable properties, getters, symbols, proto.
const log = [];
const sym = Symbol("s");
const nonEnum = Symbol("ne");

const proto = { inherited: "proto-val" };
const base = Object.create(proto);
base.a = 1;
base.b = 2;
Object.defineProperty(base, "hidden", { value: "secret", enumerable: false });
Object.defineProperty(base, "computed", {
  enumerable: true,
  get() {
    log.push("get:computed");
    return 42;
  },
});
base[sym] = "sym-val";
Object.defineProperty(base, nonEnum, { value: "ne-val", enumerable: false });

const { a, ...rest } = base;
console.log("a:", a);
console.log("rest-keys:", Object.keys(rest).join(","));
console.log("rest-inherited:", "inherited" in rest, rest.inherited);
console.log("rest-hidden:", "hidden" in rest);
console.log("rest-sym:", rest[sym], nonEnum in rest);
console.log("rest-computed:", rest.computed);
const desc = Object.getOwnPropertyDescriptor(rest, "computed");
console.log("rest-is-data:", typeof desc.get, desc.value, desc.writable);

// Spread overrides earlier properties and calls getters once
const merged = { b: 99, ...base, a: 100 };
console.log("merged:", merged.a, merged.b, merged.computed, merged[sym]);

// Spread with null/undefined/primitives
const primSpread = { ...null, ...undefined, ...123, ...true, ..."hi" };
console.log("prim:", JSON.stringify(primSpread));

// Array destructuring over strings, Sets, Maps, and custom iterables
const [c0, c1, ...crest] = "hello";
console.log("str:", c0, c1, crest.join(""));

const [s0, s1, s2 = "def"] = new Set(["x", "y"]);
console.log("set:", s0, s1, s2);

const [[k1, v1], [k2, v2]] = new Map([["p", 1], ["q", 2]]);
console.log("map:", k1, v1, k2, v2);

// Destructuring rest excludes getters already extracted
const getterObj = {
  get x() { log.push("get:x"); return 10; },
  get y() { log.push("get:y"); return 20; },
  get z() { log.push("get:z"); return 30; },
};
const { x: gx, ...gy } = getterObj;
console.log("gx:", gx, "gy:", gy.y, gy.z);

// Nested object rest inside array destructuring
const records = [
  { id: 1, role: "admin", active: true, score: 90 },
  { id: 2, role: "user", active: false, score: 45 },
];
const [{ id: id1, ...meta1 }, { id: id2, ...meta2 }] = records;
console.log("nested-rest1:", id1, JSON.stringify(meta1));
console.log("nested-rest2:", id2, JSON.stringify(meta2));

console.log("log:", log.join(","));
