// Class expressions, mixins with isolated private fields, and super in object literals.
const CounterMixin = (Base) =>
  class extends Base {
    #count = 0;
    inc(n = 1) {
      this.#count += n;
      return this.#count;
    }
    get count() {
      return this.#count;
    }
  };

const LabelMixin = (Base) =>
  class extends Base {
    #count = "label-private";
    constructor(name, ...rest) {
      super(...rest);
      this.name = name;
    }
    describe() {
      return `${this.name}[${this.#count}]`;
    }
  };

class Core {
  constructor(seed) {
    this.seed = seed;
  }
  info() {
    return `seed=${this.seed}`;
  }
}

const Enhanced = LabelMixin(CounterMixin(Core));
const item = new Enhanced("widget", 42);
item.inc(3);
item.inc(4);
console.log("mixin:", item.describe(), "count:", item.count, "info:", item.info());

const NamedExpr = class InnerName {
  static selfName() {
    return InnerName.name;
  }
  who() {
    return InnerName.name;
  }
};
console.log("expr:", NamedExpr.name, NamedExpr.selfName(), new NamedExpr().who());

const protoObj = {
  prefix: "P",
  greet(who) {
    return `${this.prefix}:${who}`;
  },
  get tag() {
    return `tag(${this.prefix})`;
  },
};

const childObj = {
  __proto__: protoObj,
  prefix: "C",
  greet(who) {
    return `${super.greet(who)}!`;
  },
  get tag() {
    return `[${super.tag}]`;
  },
};

console.log("obj super:", childObj.greet("world"), childObj.tag);
const detached = childObj.greet;
console.log("rebound:", detached.call({ prefix: "X" }, "yo"));
