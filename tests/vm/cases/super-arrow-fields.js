// super() inside an arrow function initializes the enclosing class's instance fields and refuses a second super() call.
class Base {
  constructor(x, y = 0) {
    this.b = x + y;
  }
}
const show = (f) => { try { return f(); } catch (e) { return e.name + ": " + e.message; } };

// 1. Instance fields (including one reading a base property) initialized by arrow super().
class ArrowField extends Base {
  field = 42;
  derived = this.b * 10;
  constructor(x) {
    const init = (v) => super(v);
    init(x);
  }
}
console.log("arrow", JSON.stringify(new ArrowField(3)));

// 2. Nested arrow calling super().
class NestedArrow extends Base {
  field = 99;
  constructor(x) {
    (() => () => super(x))()();
  }
}
console.log("nested", JSON.stringify(new NestedArrow(4)));

// 3. Spread super(...args) inside an arrow.
class SpreadArrow extends Base {
  field = 10;
  constructor(...args) {
    const init = (...xs) => super(...xs);
    init(...args);
  }
}
console.log("spread", JSON.stringify(new SpreadArrow(5, 6)));

// 4. Private field initialized by arrow super().
class PrivateArrow extends Base {
  #secret = 7;
  constructor(x) {
    (() => super(x))();
  }
  getSecret() { return this.#secret; }
}
const p = new PrivateArrow(8);
console.log("private", p.b, p.getSecret());

// 5. Nested derived class inside a derived constructor: each initializes its own fields.
class Outer extends Base {
  outer = 1;
  constructor() {
    class Inner extends Base {
      inner = 2;
      constructor() { (() => super(20))(); }
    }
    (() => super(10))();
    this.child = new Inner();
  }
}
console.log("nested-class", JSON.stringify(new Outer()));

// 6. Calling super() twice (directly or through an arrow) throws ReferenceError and keeps the first this.
let initCount = 0;
class DoubleDirect extends Base {
  f = ++initCount;
  constructor() {
    super(1);
    try { super(2); } catch (e) { this.caught = e.name; }
  }
}
console.log("double-direct", JSON.stringify(new DoubleDirect()), initCount);

let arrowInitCount = 0;
class DoubleArrow extends Base {
  f = ++arrowInitCount;
  constructor() {
    const go = (x) => super(x);
    go(1);
    try { go(2); } catch (e) { this.caught = e.name; }
  }
}
console.log("double-arrow", JSON.stringify(new DoubleArrow()), arrowInitCount);

// 7. A failed super() leaves this unbound, so a fallback super() succeeds and initializes fields.
class ThrowingBase {
  constructor(fail) {
    if (fail) throw new Error("nope");
    this.ok = true;
  }
}
class FallbackArrow extends ThrowingBase {
  f = 55;
  constructor() {
    const go = (fail) => super(fail);
    try { go(true); } catch {}
    go(false);
  }
}
console.log("fallback", JSON.stringify(new FallbackArrow()));

// 8. Mutating, deleting, or accessorizing Sub.prototype.constructor must not break arrow super() or fields.
class OtherBase { constructor() { this.wrong = true; } }
class Other extends OtherBase { otherField = 999; constructor() { super(); } }

class DeletedCtor extends Base {
  field = 11;
  constructor(x) { (() => super(x))(); }
}
delete DeletedCtor.prototype.constructor;
console.log("deleted-ctor", JSON.stringify(new DeletedCtor(1)), Object.getOwnPropertyNames(DeletedCtor.prototype).join(","));

class ReplacedCtor extends Base {
  field = 22;
  constructor(x) { (() => super(x))(); }
}
ReplacedCtor.prototype.constructor = Other;
console.log("replaced-ctor", JSON.stringify(new ReplacedCtor(2)));

class AccessorCtor extends Base {
  field = 33;
  constructor(x) { (() => super(x))(); }
}
Object.defineProperty(AccessorCtor.prototype, "constructor", { get() { return Other; } });
console.log("accessor-ctor", JSON.stringify(new AccessorCtor(3)));

// 9. Arrow super() in a derived constructor's default parameter expression.
class DefaultImmediate extends Base {
  field = 77;
  constructor(a = (() => super(12))()) {
    this.a = a.b;
  }
}
console.log("default-immediate", JSON.stringify(new DefaultImmediate()));

class DefaultClosure extends Base {
  field = 88;
  constructor(init = (v) => super(v)) {
    init(13);
  }
}
console.log("default-closure", JSON.stringify(new DefaultClosure()));

// 10. Reentrant super() via base callback and escaped arrow after return {}.
class CallbackBase {
  constructor(cb) {
    if (cb) cb();
    this.baseDone = true;
  }
}
class ReentrantSuper extends CallbackBase {
  field = 66;
  constructor() {
    const go = (cb) => super(cb);
    go(() => go(null));
  }
}
console.log("reentrant", show(() => JSON.stringify(new ReentrantSuper())));

let escaped;
class EscapedArrow extends Base {
  field = 44;
  constructor() {
    escaped = (v) => super(v);
    return { custom: 1 };
  }
}
console.log("escaped-1", JSON.stringify(new EscapedArrow()));
console.log("escaped-2", JSON.stringify(escaped(5)));
console.log("escaped-3", show(() => escaped(6)));

// 11. Hot loops exercising JIT compilation: inlined HotDouble and hot arrow double-super().
class HotDouble extends Base {
  constructor(twice) {
    super(1);
    if (twice) super(2);
  }
}
function makeHot(twice) { return new HotDouble(twice); }
for (let i = 0; i < 3000; i++) {
  const a = new ArrowField(i);
  if (a.b !== i || a.field !== 42 || a.derived !== i * 10) throw "arrow " + i;
  const h = makeHot(false);
  if (h.b !== 1) throw "direct " + i;
}
console.log("hot-double", show(() => makeHot(true)));

class HotArrowDouble extends Base {
  constructor(twice) {
    const go = (x) => super(x);
    go(1);
    if (twice) go(2);
  }
}
for (let i = 0; i < 3000; i++) {
  const h = new HotArrowDouble(false);
  if (h.b !== 1) throw "hot-arrow " + i;
}
console.log("hot-arrow-double", show(() => new HotArrowDouble(true)));
