const c = structuredClone({
  n: new Number(42),
  s: new String("abc"),
  b: new Boolean(true),
  f: new Boolean(false),
});
console.log(c.n instanceof Number, c.n.valueOf(), c.s instanceof String, c.s.valueOf(), c.b instanceof Boolean, c.b.valueOf(), c.f.valueOf());
