// Global Symbol registry, descriptions, property enumeration, and Symbol.species.
const local1 = Symbol("tok");
const local2 = Symbol("tok");
const global1 = Symbol.for("app.tok");
const global2 = Symbol.for("app.tok");
const empty = Symbol();
const emptyStr = Symbol("");

console.log("eq:", local1 === local2, global1 === global2, local1 === global1);
console.log("keyFor:", Symbol.keyFor(global1), Symbol.keyFor(local1));
console.log("desc:", local1.description, empty.description, emptyStr.description, global1.description);
console.log("toString:", local1.toString(), empty.toString());

// Implicit string conversion of Symbol throws TypeError
try {
  "" + local1;
  console.log("concat:ok");
} catch (e) {
  console.log("concat:", e instanceof TypeError);
}

// Object.getOwnPropertySymbols vs Object.keys vs Object.assign
const sEnum = Symbol("enum");
const sHidden = Symbol("hidden");
const obj = { a: 1, [sEnum]: "visible" };
Object.defineProperty(obj, sHidden, { value: "secret", enumerable: false });

console.log("keys:", Object.keys(obj).join(","));
console.log("syms:", Object.getOwnPropertySymbols(obj).map((s) => s.description).join(","));
const copy = Object.assign({}, obj);
console.log("assign:", copy[sEnum], sHidden in copy);

// Symbol.species on Promise and RegExp
class TaggedPromise extends Promise {
  static get [Symbol.species]() {
    return Promise;
  }
}
const tp = TaggedPromise.resolve(10);
const mapped = tp.then((v) => v + 5);
console.log("tp:", tp instanceof TaggedPromise, mapped instanceof TaggedPromise, mapped instanceof Promise);

class PlainArray extends Array {
  static get [Symbol.species]() {
    return Array;
  }
}
const pa = new PlainArray(1, 2, 3);
const sliced = pa.slice(1);
console.log("pa:", pa instanceof PlainArray, sliced instanceof PlainArray, Array.isArray(sliced), sliced.join(","));

// Symbol keys in Map/Set/JSON
const map = new Map([[local1, "L1"], [global1, "G1"]]);
console.log("map:", map.get(local1), map.get(Symbol.for("app.tok")));
console.log("json:", JSON.stringify({ [local1]: 1, ok: 2 }));

// Symbol.isConcatSpreadable on array and array-like
const unspread = [4, 5];
unspread[Symbol.isConcatSpreadable] = false;
const spreadLike = { 0: "a", 1: "b", length: 2, [Symbol.isConcatSpreadable]: true };
console.log("concat-spread:", JSON.stringify([1, 2].concat(unspread, spreadLike)));

// Symbol.toStringTag on custom object
const tagged = { [Symbol.toStringTag]: "CustomBox" };
console.log("tag:", Object.prototype.toString.call(tagged));
