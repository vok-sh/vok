// Proxy.revocable and Proxy invariant enforcement.
const { proxy, revoke } = Proxy.revocable({ x: 10, y: 20 }, {
  get(t, p, r) {
    return Reflect.get(t, p, r) * 2;
  },
});

console.log("before:", proxy.x, proxy.y);
revoke();
revoke(); // idempotent

for (const [label, fn] of [
  ["rev-get", () => proxy.x],
  ["rev-set", () => { proxy.x = 1; }],
  ["rev-has", () => "x" in proxy],
  ["rev-keys", () => Object.keys(proxy)],
  ["rev-proto", () => Object.getPrototypeOf(proxy)],
]) {
  try {
    fn();
    console.log(label, "ok");
  } catch (e) {
    console.log(label, e instanceof TypeError);
  }
}

// Invariant 1: non-writable, non-configurable property get must return exact value
const frozen = Object.defineProperty({}, "fixed", {
  value: 42,
  writable: false,
  configurable: false,
});
const badGet = new Proxy(frozen, {
  get() { return 99; },
});
try {
  badGet.fixed;
  console.log("inv-get:ok");
} catch (e) {
  console.log("inv-get:", e instanceof TypeError);
}

// Invariant 2: non-configurable property cannot be hidden by has trap
const badHas = new Proxy(frozen, {
  has() { return false; },
});
try {
  "fixed" in badHas;
  console.log("inv-has:ok");
} catch (e) {
  console.log("inv-has:", e instanceof TypeError);
}

// Invariant 3: non-configurable property cannot be omitted from ownKeys
const badKeys = new Proxy(frozen, {
  ownKeys() { return []; },
});
try {
  Object.keys(badKeys);
  console.log("inv-keys:ok");
} catch (e) {
  console.log("inv-keys:", e instanceof TypeError);
}

// Invariant 4: non-configurable property cannot be deleted
const badDel = new Proxy(frozen, {
  deleteProperty() { return true; },
});
try {
  delete badDel.fixed;
  console.log("inv-del:ok");
} catch (e) {
  console.log("inv-del:", e instanceof TypeError);
}

// Invariant 5: non-extensible target getPrototypeOf must match
const sealed = Object.preventExtensions(Object.create(null));
const badProto = new Proxy(sealed, {
  getPrototypeOf() { return Object.prototype; },
});
try {
  Object.getPrototypeOf(badProto);
  console.log("inv-proto:ok");
} catch (e) {
  console.log("inv-proto:", e instanceof TypeError);
}
