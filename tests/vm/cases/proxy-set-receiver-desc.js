const log = [];
const p = new Proxy({ a: 1 }, {
  set(t, k, v, r) {
    log.push("set:" + String(k));
    return Reflect.set(t, k, v, r);
  },
  getOwnPropertyDescriptor(t, k) {
    log.push("desc:" + String(k));
    return Reflect.getOwnPropertyDescriptor(t, k);
  },
  defineProperty(t, k, d) {
    log.push("def:" + String(k));
    return Reflect.defineProperty(t, k, d);
  },
});
p.b = 2;
console.log(log.join(","));

const target2 = Object.defineProperty({}, "x", { value: 1, writable: false, configurable: true });
const defLog = [];
const p2 = new Proxy(target2, { defineProperty(t, k, d) { defLog.push(k); return true; } });
console.log("readonly:", Reflect.set({}, "x", 2, p2), defLog.join(","));

const target3 = Object.defineProperty({}, "y", { get() { return 1; }, configurable: true });
const defLog3 = [];
const p3 = new Proxy(target3, { defineProperty(t, k, d) { defLog3.push(k); return true; } });
console.log("accessor:", Reflect.set({}, "y", 2, p3), defLog3.join(","));
