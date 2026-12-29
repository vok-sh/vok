const frozen = Object.defineProperty({}, "fixed", {
  value: 42,
  writable: false,
  configurable: false,
});

function check(label, fn) {
  try {
    fn();
    console.log(label, "ok");
  } catch (e) {
    console.log(label, e instanceof TypeError);
  }
}

check("get", () => new Proxy(frozen, { get() { return 99; } }).fixed);
check("has", () => "fixed" in new Proxy(frozen, { has() { return false; } }));
check("keys", () => Object.keys(new Proxy(frozen, { ownKeys() { return []; } })));
check("del", () => delete new Proxy(frozen, { deleteProperty() { return true; } }).fixed);
const sealed = Object.preventExtensions(Object.create(null));
check("proto", () => Object.getPrototypeOf(new Proxy(sealed, { getPrototypeOf() { return Object.prototype; } })));

try { Reflect.ownKeys(new Proxy({}, { ownKeys: () => ['a', 'a'] })); console.log('dup-miss'); }
catch (e) { console.log('ownKeys-dup:', e instanceof TypeError); }
