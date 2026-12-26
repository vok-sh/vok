// Field initialization order, multiple static blocks, computed keys, and super accessors.
const trace = [];
function log(tag, val) {
  trace.push(`${tag}:${val}`);
  return val;
}

const dynKey = "computedValue";

class Base {
  static s1 = log("Base.s1", 1);
  static {
    log("Base.static1", Base.s1);
  }
  static s2 = log("Base.s2", 2);
  static {
    log("Base.static2", Base.s2);
  }

  a = log("Base.a", 10);
  [dynKey] = log("Base.computed", 20);
  #secret = 100;

  constructor(x) {
    log("Base.ctor", x);
    this._v = x;
  }

  get value() {
    return this._v + this.#secret;
  }

  set value(v) {
    log("Base.setValue", v);
    this._v = v;
  }

  report() {
    return `Base(${this._v},${this[dynKey]})`;
  }
}

class Derived extends Base {
  static d1 = log("Derived.d1", 3);
  static {
    log("Derived.static", Derived.d1 + Base.s2);
  }

  b = log("Derived.b", this.a + 5);

  constructor(x) {
    log("Derived.beforeSuper", x);
    super(x * 2);
    log("Derived.afterSuper", this.b);
  }

  get value() {
    return super.value * 10;
  }

  set value(v) {
    log("Derived.setValue", v);
    super.value = v + 1;
  }

  report() {
    return `${super.report()}->Derived(${this.b})`;
  }
}

const d = new Derived(7);
console.log("initial value:", d.value);
d.value = 50;
console.log("updated value:", d.value, "report:", d.report());
console.log("own keys:", Object.keys(d).join(","));
console.log("trace:", trace.join(" | "));
