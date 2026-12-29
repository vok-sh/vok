const c = structuredClone({
  n: new Number(42),
  s: new String("abc"),
  b: new Boolean(true),
  f: new Boolean(false),
});
console.log(c.n instanceof Number, c.n.valueOf(), c.s instanceof String, c.s.valueOf(), c.b instanceof Boolean, c.b.valueOf(), c.f.valueOf());

const OrigBool = globalThis.Boolean;
const OrigNum = globalThis.Number;
const OrigStr = globalThis.String;
const OrigObj = globalThis.Object;
globalThis.Boolean = function () { throw new Error("hijacked Boolean"); };
globalThis.Number = function () { throw new Error("hijacked Number"); };
globalThis.String = function () { throw new Error("hijacked String"); };
globalThis.Object = function () { throw new Error("hijacked Object"); };
const c2 = structuredClone([new OrigBool(true), new OrigNum(7), new OrigStr("hi"), OrigObj(9n)]);
globalThis.Boolean = OrigBool;
globalThis.Number = OrigNum;
globalThis.String = OrigStr;
globalThis.Object = OrigObj;
console.log(c2[0] instanceof Boolean, c2[0].valueOf(), c2[1] instanceof Number, c2[1].valueOf(), c2[2] instanceof String, c2[2].valueOf(), typeof c2[3], c2[3].valueOf());
