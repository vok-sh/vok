function checkThrows(fn) {
  try { fn(); return "no-throw"; } catch (e) { return e.name; }
}

// Revoked function proxy remains typeof "function" when wrapped
const rev = Proxy.revocable(function () {}, {});
rev.revoke();
const wrapped = new Proxy(rev.proxy, {});
console.log("revoked-fn:", typeof wrapped);

// get invariant: non-configurable accessor with undefined getter
const accTarget = {};
Object.defineProperty(accTarget, "a", { set() {}, configurable: false });
const accProxy = new Proxy(accTarget, { get() { return 1; } });
console.log("get-acc-undef:", checkThrows(() => accProxy.a));

// set invariants
const roTarget = {};
Object.defineProperty(roTarget, "x", { value: 1, writable: false, configurable: false });
Object.defineProperty(roTarget, "y", { get() { return 1; }, configurable: false });
const setProxy = new Proxy(roTarget, { set() { return true; } });
console.log("set-ro:", checkThrows(() => { setProxy.x = 2; }));
console.log("set-no-setter:", checkThrows(() => { setProxy.y = 2; }));

// ownKeys duplicate entries
const dupProxy = new Proxy({}, { ownKeys() { return ["a", "a"]; } });
console.log("ownKeys-dup:", checkThrows(() => Reflect.ownKeys(dupProxy)));

// getOwnPropertyDescriptor invariants
const descTarget = Object.defineProperty({}, "k", { value: 1, configurable: false });
const descProxy = new Proxy(descTarget, { getOwnPropertyDescriptor() { return undefined; } });
console.log("gopd-undef:", checkThrows(() => Object.getOwnPropertyDescriptor(descProxy, "k")));

// defineProperty invariants
const defTarget = Object.preventExtensions({});
const defProxy = new Proxy(defTarget, { defineProperty() { return true; } });
console.log("def-nonext:", checkThrows(() => Reflect.defineProperty(defProxy, "a", { value: 1 })));

// isExtensible / preventExtensions / setPrototypeOf invariants
const extProxy = new Proxy({}, { isExtensible() { return false; } });
console.log("isExt-mismatch:", checkThrows(() => Object.isExtensible(extProxy)));
const prevProxy = new Proxy({}, { preventExtensions() { return true; } });
console.log("prevExt-ext:", checkThrows(() => Object.preventExtensions(prevProxy)));
const spTarget = Object.preventExtensions({});
const spProxy = new Proxy(spTarget, { setPrototypeOf() { return true; } });
console.log("setProto-nonext:", checkThrows(() => Object.setPrototypeOf(spProxy, {})));

// deleteProperty fallback on non-configurable property returns false in sloppy mode
const delTarget = Object.defineProperty({}, "f", { value: 1, configurable: false });
const delProxy = new Proxy(delTarget, {});
console.log("del-sloppy:", delete delProxy.f, Reflect.deleteProperty(delProxy, "f"));

// Reflect method lengths
console.log("reflect-len:", Reflect.apply.length, Reflect.get.length, Reflect.has.length, Reflect.set.length);

// Large-N ownKeys invariant checks (O(N^2) regression guard)
{
  const N = 4000;
  const keys = [];
  const target = {};
  for (let i = 0; i < N; i++) {
    const k = "k" + i;
    keys.push(k);
    target[k] = i;
  }
  Object.freeze(target);

  const reversed = keys.slice().reverse();
  const out = Reflect.ownKeys(new Proxy(target, { ownKeys: () => reversed }));
  console.log("large-ok:", out.length === N && out[0] === "k" + (N - 1));

  const dup = keys.slice();
  dup[N - 1] = keys[0];
  console.log("large-dup:", checkThrows(() => Reflect.ownKeys(new Proxy(target, { ownKeys: () => dup }))));

  const missing = keys.slice(0, N - 1);
  console.log("large-missing:", checkThrows(() => Reflect.ownKeys(new Proxy(target, { ownKeys: () => missing }))));

  const extra = keys.concat(["extra"]);
  console.log("large-extra:", checkThrows(() => Reflect.ownKeys(new Proxy(target, { ownKeys: () => extra }))));
}

// checkOwnKeysInvariant: exotic targets, nested proxies, and key type check before duplicates
{
  function checkMsg(fn) {
    try { fn(); return "no-throw"; } catch (e) { return e.name + ":" + (e.message || ""); }
  }

  // Frozen Array: valid, missing key, extra key; extensible Array missing "length"
  const frozenArr = Object.freeze([10, 20]);
  console.log("frozen-arr-ok:", Reflect.ownKeys(new Proxy(frozenArr, { ownKeys: () => ["0", "1", "length"] })).join(","));
  console.log("frozen-arr-missing:", checkThrows(() => Reflect.ownKeys(new Proxy(frozenArr, { ownKeys: () => ["0", "length"] }))));
  console.log("frozen-arr-extra:", checkThrows(() => Reflect.ownKeys(new Proxy(frozenArr, { ownKeys: () => ["0", "1", "length", "x"] }))));
  console.log("ext-arr-missing-len:", checkThrows(() => Reflect.ownKeys(new Proxy([10, 20], { ownKeys: () => ["0", "1"] }))));

  // Frozen boxed String: valid, missing index, missing length, extra key; extensible missing "0" / "length"
  const frozenStr = Object.freeze(new String("ab"));
  console.log("frozen-str-ok:", Reflect.ownKeys(new Proxy(frozenStr, { ownKeys: () => ["0", "1", "length"] })).join(","));
  console.log("frozen-str-missing-idx:", checkThrows(() => Reflect.ownKeys(new Proxy(frozenStr, { ownKeys: () => ["1", "length"] }))));
  console.log("frozen-str-missing-len:", checkThrows(() => Reflect.ownKeys(new Proxy(frozenStr, { ownKeys: () => ["0", "1"] }))));
  console.log("frozen-str-extra:", checkThrows(() => Reflect.ownKeys(new Proxy(frozenStr, { ownKeys: () => ["0", "1", "length", "x"] }))));
  const extStr = new String("a");
  console.log("ext-str-missing-0:", checkThrows(() => Reflect.ownKeys(new Proxy(extStr, { ownKeys: () => ["length"] }))));
  console.log("ext-str-missing-len:", checkThrows(() => Reflect.ownKeys(new Proxy(extStr, { ownKeys: () => ["0"] }))));

  // TypedArray: extensible valid & missing (indices configurable in ES2020+), plus non-extensible empty TypedArray
  const extTA = new Uint8Array(2);
  console.log("ext-ta-ok:", Reflect.ownKeys(new Proxy(extTA, { ownKeys: () => ["0", "1"] })).join(","));
  console.log("ext-ta-subset:", Reflect.ownKeys(new Proxy(extTA, { ownKeys: () => ["0"] })).join(","));
  const nonExtTA = Object.preventExtensions(new Uint8Array(0));
  console.log("nonext-ta-ok:", Reflect.ownKeys(new Proxy(nonExtTA, { ownKeys: () => [] })).join(","));
  console.log("nonext-ta-extra:", checkThrows(() => Reflect.ownKeys(new Proxy(nonExtTA, { ownKeys: () => ["0"] }))));

  // Nested Proxy over frozen target: valid, extra key rejected, missing key rejected
  const innerFrozen = new Proxy(Object.freeze({ a: 1 }), {});
  console.log("nested-frozen-ok:", Reflect.ownKeys(new Proxy(innerFrozen, { ownKeys: () => ["a"] })).join(","));
  console.log("nested-frozen-extra:", checkThrows(() => Reflect.ownKeys(new Proxy(innerFrozen, { ownKeys: () => ["a", "extra"] }))));
  console.log("nested-frozen-missing:", checkThrows(() => Reflect.ownKeys(new Proxy(innerFrozen, { ownKeys: () => [] }))));

  // Nested Proxy with custom getOwnPropertyDescriptor reporting non-configurable key
  const ncBase = Object.defineProperty({}, "k", { value: 42, configurable: false, enumerable: true, writable: false });
  const innerGopd = new Proxy(ncBase, {
    getOwnPropertyDescriptor(t, p) {
      if (p === "k") return { value: 42, configurable: false, enumerable: true, writable: false };
      return Reflect.getOwnPropertyDescriptor(t, p);
    }
  });
  console.log("nested-gopd-ok:", Reflect.ownKeys(new Proxy(innerGopd, { ownKeys: () => ["k"] })).join(","));
  console.log("nested-gopd-missing:", checkThrows(() => Reflect.ownKeys(new Proxy(innerGopd, { ownKeys: () => [] }))));

  // Key type check must happen before duplicate check ([1, 1] -> invalid property name, not duplicate)
  const dupNumMsg = checkMsg(() => Reflect.ownKeys(new Proxy({}, { ownKeys: () => [1, 1] })));
  console.log("key-type-before-dup:", dupNumMsg.startsWith("TypeError:") && !/duplicate/i.test(dupNumMsg));
}
