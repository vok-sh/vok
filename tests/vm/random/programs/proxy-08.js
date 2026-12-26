// Reactive observable store built with deep Proxy membrane and Proxy prototype.
const changes = [];

function reactive(obj, path = "") {
  if (obj === null || typeof obj !== "object") return obj;
  const cache = new WeakMap();

  function wrap(target, prefix) {
    if (cache.has(target)) return cache.get(target);
    const proxy = new Proxy(target, {
      get(t, prop, receiver) {
        const val = Reflect.get(t, prop, receiver);
        if (val !== null && typeof val === "object" && typeof prop !== "symbol") {
          const nextPath = prefix ? prefix + "." + String(prop) : String(prop);
          return wrap(val, nextPath);
        }
        return val;
      },
      set(t, prop, val, receiver) {
        const oldVal = t[prop];
        const ok = Reflect.set(t, prop, val, receiver);
        if (ok && oldVal !== val) {
          const key = prefix ? prefix + "." + String(prop) : String(prop);
          changes.push(`${key}:${oldVal}->${val}`);
        }
        return ok;
      },
      deleteProperty(t, prop) {
        const had = prop in t;
        const ok = Reflect.deleteProperty(t, prop);
        if (ok && had) {
          const key = prefix ? prefix + "." + String(prop) : String(prop);
          changes.push(`del:${key}`);
        }
        return ok;
      },
    });
    cache.set(target, proxy);
    return proxy;
  }

  return wrap(obj, path);
}

const state = reactive({
  user: { name: "Alice", score: 10 },
  items: [1, 2, 3],
});

state.user.name = "Bob";
state.user.score += 5;
state.user.score = 15; // no-op change
state.items.push(4);
delete state.user.score;

console.log("state:", JSON.stringify(state));
console.log("changes:", changes.join(" | "));

// Proxy as prototype (receiver is the child object, not the proxy)
const protoTrace = [];
const protoProxy = new Proxy(
  {
    get label() {
      return "child:" + this.id;
    },
  },
  {
    get(t, prop, receiver) {
      protoTrace.push("proto-get:" + String(prop) + ":isChild=" + (receiver === child));
      return Reflect.get(t, prop, receiver);
    },
  }
);
const child = Object.create(protoProxy);
child.id = "C42";
console.log("child-label:", child.label);
console.log("protoTrace:", protoTrace.join(","));
