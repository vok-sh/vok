// Closure chains, mutual recursion, and nested arrow/regular `this` binding.
const obj = {
  prefix: "OBJ",
  values: [1, 2, 3, 4],
  formatAll() {
    const arrow = (v) => this.prefix + ":" + v;
    return this.values.map(arrow);
  },
  makeNested() {
    return () => () => this.prefix;
  },
  regularVsArrow() {
    const innerRegular = function () {
      return this ? this.prefix : "no-this";
    };
    const innerArrow = () => this.prefix;
    return [innerRegular.call({ prefix: "CALL" }), innerArrow.call({ prefix: "IGNORED" })];
  },
};

console.log("formatAll:", obj.formatAll().join(","));
console.log("nested:", obj.makeNested()()());
console.log("regVsArr:", obj.regularVsArrow().join("|"));

// Mutual recursion via closures inside an IIFE
const { isEven, isOdd } = (() => {
  let calls = 0;
  function isEven(n) {
    calls++;
    if (n === 0) return true;
    return isOdd(n - 1);
  }
  function isOdd(n) {
    calls++;
    if (n === 0) return false;
    return isEven(n - 1);
  }
  return {
    isEven: (n) => [isEven(n), calls],
    isOdd: (n) => [isOdd(n), calls],
  };
})();
console.log("mutual:", isEven(6).join(":"), isOdd(5).join(":"));

// Deep closure chain capturing variables at every level
function level1(a) {
  let sum = a;
  return function level2(b) {
    sum += b;
    let prod = a * b;
    return function level3(c) {
      sum += c;
      prod *= c;
      return function level4(d) {
        return [a, b, c, d, sum + d, prod + d];
      };
    };
  };
}
const l3 = level1(2)(3)(4);
console.log("deep1:", l3(5).join(","));
console.log("deep2:", l3(10).join(","));

// Bound functions preserve `this` and partial args
function combine(a, b, c) {
  return `${this.tag}:${a}-${b}-${c}`;
}
const b1 = combine.bind({ tag: "T1" }, "x");
const b2 = b1.bind({ tag: "T2" }, "y");
console.log("bind:", b1("y", "z"), b2("z"));
