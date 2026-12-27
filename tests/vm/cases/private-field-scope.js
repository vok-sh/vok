const A = (Base) => class extends Base {
  #x = 0;
  inc(n) { this.#x += n; return this.#x; }
  get x() { return this.#x; }
};
const B = (Base) => class extends Base {
  #x = "label";
  label() { return this.#x; }
};
class C extends B(A(Object)) {}
const c = new C();
c.inc(3);
c.inc(4);
console.log(c.label(), c.x);
