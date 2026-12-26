// Closures in for/for-of/for-in loops: let per-iteration bindings vs var.
const letFns = [];
for (let i = 0; i < 5; i++) {
  letFns.push(() => i);
}
console.log("let-basic:", letFns.map((f) => f()).join(","));

const varFns = [];
for (var j = 0; j < 5; j++) {
  varFns.push(() => j);
}
console.log("var-basic:", varFns.map((f) => f()).join(","));

// Mutating let loop variable inside closure and inside update expression
const mutFns = [];
for (let k = 0; k < 4; k++) {
  mutFns.push(() => {
    k += 10;
    return k;
  });
}
console.log("mut-1:", mutFns.map((f) => f()).join(","));
console.log("mut-2:", mutFns.map((f) => f()).join(","));

// Closure captured in loop initializer/test/update
const initFns = [];
const bodyFns = [];
for (
  let n = 0, snap = () => n;
  n < 3;
  n++
) {
  initFns.push(snap);
  bodyFns.push(() => n);
  n += 0;
}
console.log("init-snap:", initFns.map((f) => f()).join(","));
console.log("body-snap:", bodyFns.map((f) => f()).join(","));

// Destructuring in for-of loop header with closures
const pairs = [
  { id: "a", vals: [1, 2] },
  { id: "b", vals: [3, 4] },
  { id: "c", vals: [5] },
];
const readers = [];
for (let { id, vals: [x, y = 99] } of pairs) {
  readers.push(() => id + ":" + (x + y));
  x = -1; // mutates only this iteration's binding
}
console.log("for-of-mut:", readers.map((f) => f()).join(","));

// for-in with let closure
const obj = { alpha: 10, beta: 20, gamma: 30 };
const keyReaders = [];
for (let k in obj) {
  keyReaders.push(() => k + "=" + obj[k]);
}
console.log("for-in:", keyReaders.map((f) => f()).join(","));

// Nested loops with inner and outer let captures
const grid = [];
for (let r = 0; r < 3; r++) {
  for (let c = 0; c < 3; c++) {
    grid.push(() => r * 10 + c);
  }
}
console.log("grid:", grid.map((f) => f()).join(","));

// Closure over catch binding
const catchers = [];
for (let i = 0; i < 3; i++) {
  try {
    throw { code: i, msg: "e" + i };
  } catch ({ code, msg }) {
    catchers.push(() => msg + "#" + code);
  }
}
console.log("catch:", catchers.map((f) => f()).join(","));
