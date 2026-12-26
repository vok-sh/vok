// Proxy property traps: get, set, has, deleteProperty, ownKeys, descriptors, defineProperty.
const log = [];
const target = { a: 1, _secret: 99, b: 2 };

const p = new Proxy(target, {
  get(t, prop, receiver) {
    log.push("get:" + String(prop));
    if (typeof prop === "string" && prop.startsWith("_")) return undefined;
    return Reflect.get(t, prop, receiver);
  },
  set(t, prop, value, receiver) {
    log.push("set:" + String(prop) + "=" + value);
    if (typeof prop === "string" && prop.startsWith("_")) return false;
    return Reflect.set(t, prop, value, receiver);
  },
  has(t, prop) {
    log.push("has:" + String(prop));
    if (typeof prop === "string" && prop.startsWith("_")) return false;
    return Reflect.has(t, prop);
  },
  deleteProperty(t, prop) {
    log.push("del:" + String(prop));
    if (typeof prop === "string" && prop.startsWith("_")) return false;
    return Reflect.deleteProperty(t, prop);
  },
  ownKeys(t) {
    log.push("ownKeys");
    return Reflect.ownKeys(t).filter((k) => !(typeof k === "string" && k.startsWith("_")));
  },
  getOwnPropertyDescriptor(t, prop) {
    log.push("desc:" + String(prop));
    if (typeof prop === "string" && prop.startsWith("_")) return undefined;
    return Reflect.getOwnPropertyDescriptor(t, prop);
  },
  defineProperty(t, prop, desc) {
    log.push("def:" + String(prop));
    if (typeof prop === "string" && prop.startsWith("_")) return false;
    return Reflect.defineProperty(t, prop, desc);
  },
});

console.log("read:", p.a, p._secret, "a" in p, "_secret" in p);
p.c = 3;
console.log("keys:", Object.keys(p).join(","));

// Strict mode false return from set/delete throws TypeError
(function () {
  "use strict";
  try {
    p._secret = 5;
  } catch (e) {
    console.log("strict-set:", e instanceof TypeError);
  }
  try {
    delete p._secret;
  } catch (e) {
    console.log("strict-del:", e instanceof TypeError);
  }
})();

console.log("del-b:", delete p.b, "has-b:", "b" in target);
Object.defineProperty(p, "d", { value: 4, enumerable: true, configurable: true });
console.log("d:", p.d, "keys2:", Object.keys(p).join(","));
console.log("logCount:", log.length);
