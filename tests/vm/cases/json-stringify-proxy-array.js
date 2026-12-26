const p = new Proxy([1, 2, 3], {
  get(t, k, r) {
    if (k === "1") return 20;
    return Reflect.get(t, k, r);
  },
});
console.log(JSON.stringify(p));
console.log(JSON.stringify({ arr: p }));

const nested = new Proxy(new Proxy(["a", "b"], {}), {});
console.log(JSON.stringify(nested));

const { proxy, revoke } = Proxy.revocable([1, 2], {});
revoke();
try {
  JSON.stringify(proxy);
  console.log("no-throw");
} catch (e) {
  console.log(e.name);
}
