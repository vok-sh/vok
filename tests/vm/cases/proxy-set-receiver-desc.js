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
