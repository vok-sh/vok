class Base {
  constructor(v) {
    this.v = v;
  }
  getVal() {
    return this.v;
  }
}

const log = [];
const ProxiedBase = new Proxy(Base, {
  construct(target, args, newTarget) {
    log.push(`construct:${args.join(",")}:${newTarget.name}`);
    return Reflect.construct(target, args, newTarget);
  },
});

class Sub extends ProxiedBase {
  constructor(v, extra) {
    super(v);
    this.extra = extra;
  }
}

const s = new Sub(10, "hi");
console.log(s.getVal(), s.extra, s instanceof Sub, s instanceof Base);
console.log(log.join("|"));

for (const badProto of [Symbol(), 1n]) {
  try {
    class Bad extends new Proxy(function () {}, { get(t, k) { return k === "prototype" ? badProto : t[k]; } }) {}
    console.log("badProto-miss", typeof badProto);
  } catch (e) {
    console.log("badProto:", typeof badProto, e instanceof TypeError);
  }
}
