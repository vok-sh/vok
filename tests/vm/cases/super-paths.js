// A derived constructor with several calls of super(): each way through it has its own.
class B { constructor(t) { this.t = t; } }
const show = (f) => { try { return f(); } catch (e) { return e.name; } };
class A1 extends B { constructor(a) { if (a) { super(1); return; } super(2); } }
class A2 extends B { constructor(a) { switch (a) { case 0: super(0); break; case 1: super(1); return; default: super(9); } this.u = a; } }
class A3 extends B { constructor(a) { try { if (a) throw 1; super(1); } catch { super(2); } this.u = a; } }
class A4 extends B { constructor(a) { a ? super(1) : super(2); return; } }
class A5 extends B { constructor(a) { if (a) return; super(2); } }
class A6 extends B { constructor(a) { if (a) return { t: "o" }; super(2); } }
class A7 extends B { constructor(a) { if (a) super(1); return; } }
class A8 extends B { constructor(a) { for (let i = 0; ; i++) { if (i === a) { super(i); break; } } const f = () => this.t; this.u = f(); } }
class A9 extends B { constructor(a) { const f = (x) => { super(x); }; if (a) { f(5); return; } f(6); } }
class A11 extends B { constructor(a) { try { super(a); return; } finally { this.u = "f"; } } }
class A12 extends B { constructor(a) { a && super(1); a || super(2); this.u = 1; } }
for (const C of [A1, A2, A3, A4, A5, A6, A7, A8, A9, A11, A12]) console.log(C.name, show(() => JSON.stringify(new C(0))), show(() => JSON.stringify(new C(1))));
