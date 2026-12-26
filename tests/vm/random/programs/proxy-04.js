// Comprehensive Reflect API: all 13 methods and receiver forwarding.
const base = {
  _v: 10,
  get val() {
    return this._v + 1;
  },
  set val(n) {
    this._v = n * 2;
  },
};

const recv = { _v: 100 };
console.log("get-base:", Reflect.get(base, "val"));
console.log("get-recv:", Reflect.get(base, "val", recv));
console.log("set-recv:", Reflect.set(base, "val", 50, recv), "base._v:", base._v, "recv._v:", recv._v);

// Reflect.has, defineProperty, getOwnPropertyDescriptor, deleteProperty
const obj = { a: 1 };
console.log("has:", Reflect.has(obj, "a"), Reflect.has(obj, "toString"), Reflect.has(obj, "nope"));
console.log("def1:", Reflect.defineProperty(obj, "b", { value: 2, writable: false, enumerable: true, configurable: false }));
console.log("def2-fail:", Reflect.defineProperty(obj, "b", { value: 3 }));
console.log("desc:", Reflect.getOwnPropertyDescriptor(obj, "b").value, Reflect.getOwnPropertyDescriptor(obj, "b").writable);
console.log("del-a:", Reflect.deleteProperty(obj, "a"), "del-b:", Reflect.deleteProperty(obj, "b"));

// Reflect.ownKeys ordering: integer indices ascending, then strings, then symbols
const s1 = Symbol("s1");
const s2 = Symbol("s2");
const keyed = { b: 1, 2: "two", a: 2, 0: "zero", 10: "ten", [s1]: 1, [s2]: 2 };
console.log("ownKeys:", Reflect.ownKeys(keyed).map((k) => String(k)).join(","));

// Reflect.apply and Reflect.construct with custom newTarget
function Point(x, y) {
  this.x = x;
  this.y = y;
  this.nt = new.target ? new.target.name : "none";
}
function AltTarget() {}
AltTarget.prototype.tag = "ALT";

console.log("apply:", Reflect.apply(Math.max, null, [3, 9, 1, 7]));
const p1 = Reflect.construct(Point, [3, 4]);
const p2 = Reflect.construct(Point, [5, 6], AltTarget);
console.log("p1:", p1.x, p1.y, p1.nt, p1 instanceof Point);
console.log("p2:", p2.x, p2.y, p2.nt, p2.tag, p2 instanceof AltTarget, p2 instanceof Point);

// Reflect.getPrototypeOf / setPrototypeOf / isExtensible / preventExtensions
const proto = { p: 77 };
const x = {};
console.log("setProto:", Reflect.setPrototypeOf(x, proto), "getProto:", Reflect.getPrototypeOf(x) === proto, "x.p:", x.p);
console.log("ext:", Reflect.isExtensible(x), Reflect.preventExtensions(x), Reflect.isExtensible(x));
console.log("setProto-frozen:", Reflect.setPrototypeOf(x, null));
console.log("def-nonext:", Reflect.defineProperty(x, "z", { value: 1 }));

// Reflect.has with Symbol keys and prototype chain
const symKey = Symbol("k");
const parent = { inherited: 42, [symKey]: "sym-val" };
const child = Object.create(parent);
child.own = 7;
console.log("has-chain:", Reflect.has(child, "own"), Reflect.has(child, "inherited"), Reflect.has(child, symKey));
console.log("get-sym:", Reflect.get(child, symKey));

// Reflect.set on non-writable property returns false without throwing
const ro = {};
Reflect.defineProperty(ro, "c", { value: 99, writable: false, configurable: true });
console.log("set-ro:", Reflect.set(ro, "c", 100), ro.c);

// Reflect.construct with built-in Array
const arr = Reflect.construct(Array, [10, 20, 30]);
console.log("arr:", Array.isArray(arr), arr.join(","));
