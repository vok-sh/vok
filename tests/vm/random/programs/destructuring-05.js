// TDZ, block scoping, shadowing, and closure hoisting semantics.
const out = [];

// TDZ in block scope before let/const declaration
let x = "outer-x";
{
  try {
    out.push(x);
  } catch (e) {
    out.push("tdz-block:" + (e instanceof ReferenceError));
  }
  let x = "inner-x";
  out.push("after-let:" + x);
}
out.push("outer-still:" + x);

// TDZ in default parameter referencing self or later parameter
function tdzParam(a = b, b = 1) {
  return a + b;
}
try {
  tdzParam();
} catch (e) {
  out.push("tdz-param:" + (e instanceof ReferenceError));
}
out.push("tdz-param-ok:" + tdzParam(10));

// Closure defined before let declaration, called after initialization
function lateRead() {
  const read = () => val;
  try {
    read();
  } catch (e) {
    out.push("late-before:" + (e instanceof ReferenceError));
  }
  let val = 77;
  out.push("late-after:" + read());
}
lateRead();

// Switch statement shared lexical scope across cases
function switchScope(k) {
  switch (k) {
    case 1: {
      let msg = "one";
      return msg;
    }
    case 2: {
      let msg = "two";
      return msg;
    }
    default:
      return "other";
  }
}
out.push("switch:" + switchScope(1) + "," + switchScope(2));

// Named function expression binding is immutable inside (strict throws, sloppy ignores)
const fact = function inner(n) {
  "use strict";
  if (n <= 1) return 1;
  try {
    inner = null;
  } catch (e) {
    if (n === 3) out.push("nfe-const:" + (e instanceof TypeError));
  }
  return n * inner(n - 1);
};
out.push("fact:" + fact(5));

// Sloppy mode NFE assignment silently ignored
const sloppyNfe = function self(n) {
  self = 123;
  return typeof self === "function" ? n + 1 : -1;
};
out.push("sloppy-nfe:" + sloppyNfe(9));

// Hoisted var vs block let
function hoistTest() {
  const a = typeof hoistedVar;
  var hoistedVar = 5;
  return a + ":" + hoistedVar;
}
out.push("hoist:" + hoistTest());

for (const line of out) console.log(line);
