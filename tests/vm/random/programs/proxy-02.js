// Proxy function/prototype/extensibility traps: apply, construct, getPrototypeOf, etc.
const trace = [];

function Box(x, y) {
  this.x = x;
  this.y = y;
}
Box.prototype.sum = function () {
  return this.x + this.y;
};

const BoxProxy = new Proxy(Box, {
  apply(target, thisArg, args) {
    trace.push("apply:" + args.join(","));
    return args.reduce((a, b) => a + b, 0) * 10;
  },
  construct(target, args, newTarget) {
    trace.push("construct:" + args.join(",") + ":sameNT=" + (newTarget === BoxProxy));
    const inst = Reflect.construct(target, args.map((v) => v + 1), newTarget);
    inst.tagged = true;
    return inst;
  },
});

console.log("call:", BoxProxy(2, 3, 4));
const b = new BoxProxy(10, 20);
console.log("new:", b.x, b.y, b.sum(), b.tagged, b instanceof Box);

// Prototype and extensibility traps
const customProto = { kind: "custom", greet() { return "hi:" + this.name; } };
const raw = { name: "world" };
let extBlocked = false;

const protoProxy = new Proxy(raw, {
  getPrototypeOf(t) {
    trace.push("getProto");
    return customProto;
  },
  setPrototypeOf(t, proto) {
    trace.push("setProto");
    return false;
  },
  isExtensible(t) {
    trace.push("isExt");
    return Reflect.isExtensible(t);
  },
  preventExtensions(t) {
    trace.push("prevExt");
    extBlocked = true;
    return Reflect.preventExtensions(t);
  },
});

console.log("proto:", Object.getPrototypeOf(protoProxy) === customProto);
console.log("isProtoOf:", customProto.isPrototypeOf(protoProxy));
console.log("setProto:", Reflect.setPrototypeOf(protoProxy, null));
console.log("ext-before:", Object.isExtensible(protoProxy));
Object.preventExtensions(protoProxy);
console.log("ext-after:", Object.isExtensible(protoProxy), extBlocked);

// Subclassing a Proxy constructor
class SubBox extends BoxProxy {
  constructor(x, y, z) {
    super(x, y);
    this.z = z;
  }
}
const sb = new SubBox(1, 2, 3);
console.log("sub:", sb.x, sb.y, sb.z, sb.tagged, sb instanceof SubBox, sb instanceof Box);
console.log("trace:", trace.join(" | "));
