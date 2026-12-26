// Parameter destructuring, default parameter scope, and closures in defaults.
const outer = "outer";

function paramScope(a = outer, b = () => a) {
  var outer = "inner-var";
  let local = "local";
  return [a, b(), outer, local];
}
console.log("paramScope:", paramScope().join("|"));
console.log("paramScope2:", paramScope("custom").join("|"));

// Default parameter capturing earlier parameter while body shadows with var
function shadowVar(x, f = () => x) {
  var x = 999;
  return [x, f()];
}
console.log("shadowVar:", shadowVar(42).join(","));

// Mutating parameter inside default closure vs body var
function mutateDefault(x = 1, inc = () => ++x) {
  var y = inc();
  return [x, y, inc()];
}
console.log("mutateDefault:", mutateDefault().join(","));

// Destructured parameters with defaults referencing earlier parameters
function buildRecord(
  { id, name = "item-" + id },
  [scale = 1, offset = id * 10] = [],
  summary = () => `${name}@${scale}+${offset}`
) {
  return summary();
}
console.log("rec1:", buildRecord({ id: 3 }));
console.log("rec2:", buildRecord({ id: 4, name: "box" }, [2]));
console.log("rec3:", buildRecord({ id: 5, name: "pin" }, [3, 7]));

// Function.length with defaults and destructuring
function f1(a, b, c) {}
function f2(a, b = 1, c) {}
function f3({ a }, [b], ...rest) {}
function f4({ a } = {}, b) {}
console.log("lengths:", f1.length, f2.length, f3.length, f4.length);

// Arguments object with defaults (non-mapped) vs simple parameters (mapped in sloppy)
function sloppyMapped(a, b) {
  a = 100;
  return [arguments[0], arguments[1], arguments.length];
}
function withDefault(a, b = 2) {
  a = 100;
  return [arguments[0], arguments[1], arguments.length];
}
function strictUnmapped(a, b) {
  "use strict";
  a = 100;
  return [arguments[0], arguments[1], arguments.length];
}
console.log("sloppy:", sloppyMapped(1, 2).join(","));
console.log("withDef:", withDefault(1).join(","));
console.log("strict:", strictUnmapped(1, 2).join(","));

// Arrow function with destructuring, rest, and lexical arguments
function outerArgs() {
  const pick = ({ k = 0 }, ...rest) => [arguments[k], rest.join("-")];
  return pick({ k: 1 }, "x", "y");
}
console.log("outerArgs:", outerArgs("first", "second").join("|"));
