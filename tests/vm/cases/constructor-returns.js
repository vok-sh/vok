// What a derived constructor returns, and when it is the object that super() made.
class B { constructor(t) { this.t = t; } }
const show = (f) => { try { const v = f(); return v instanceof B ? "B" + JSON.stringify(v) : JSON.stringify(v); } catch (e) { return e.name + ": " + e.message; } };
const make = [
  class extends B { constructor(v) { super(1); return v; } },
  class extends B { constructor(v) { if (v !== 0) return v; super(1); } },
  class extends B { constructor(v) { super(1); try { return v; } finally { this.z = 1; } } },
  class extends B { constructor(v) { super(1); for (const x of [v]) { if (x) return; } this.end = 1; } },
  class extends B { f = 7; constructor(v) { super(1); { let v = 2; if (v) return; } } },
  class extends B { constructor(v) { super(1); return v ? this : undefined; } },
];
for (const [i, C] of make.entries()) for (const v of [undefined, null, 0, 1, "s", { o: 1 }, [3], true, Symbol.iterator]) console.log(i, typeof v, show(() => new C(v)));
class D extends make[4] { constructor() { super(3); return; } }
for (let i = 0; i < 3000; i++) { const d = new D(); if (d.t !== 1 || d.f !== 7 || !(d instanceof D)) throw i; }
console.log(show(() => new D()));
