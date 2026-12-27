function* gen() {
  yield 1;
  yield 2;
}
gen.prototype.tag = "custom";
const g = gen();
console.log(Object.getPrototypeOf(g) === gen.prototype);
console.log(g.tag);
console.log(Object.getPrototypeOf(Object.getPrototypeOf(Object.getPrototypeOf(g))) === Iterator.prototype);
console.log(g.next().value, g.next().value, g.next().done);
