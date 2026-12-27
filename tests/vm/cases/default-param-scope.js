const outer = "outer";
function paramScope(a = outer, b = () => a) {
  var outer = "inner-var";
  let local = "local";
  return [a, b(), outer, local];
}
console.log(paramScope().join("|"));

function shadowVar(x, f = () => x) {
  var x = 999;
  return [x, f()];
}
console.log(shadowVar(42).join(","));

function mutateDefault(x = 1, inc = () => ++x) {
  var y = inc();
  return [x, y, inc()];
}
console.log(mutateDefault().join(","));
