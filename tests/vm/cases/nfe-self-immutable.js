const strictFn = function inner(n) {
  "use strict";
  if (n <= 1) return 1;
  try { inner = null; } catch (e) { if (n === 3) console.log("strict:", e instanceof TypeError); }
  return n * inner(n - 1);
};
console.log("fact:", strictFn(5));

const sloppyFn = function self(n) {
  self = 123;
  return typeof self === "function" ? n + 1 : -1;
};
console.log("sloppy:", sloppyFn(9));
