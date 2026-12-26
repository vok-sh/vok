// Number.prototype.toFixed, toPrecision, toExponential edge cases.
const nums = [0, -0, 1, -1, 0.5, 1.005, 12345.6789, 1e-7, 1e20, 1e21, -0.000001234, NaN, Infinity, -Infinity];

for (const n of nums) {
  const label = Object.is(n, -0) ? "-0" : String(n);
  console.log(
    label,
    "fix0:", n.toFixed(0),
    "fix2:", n.toFixed(2),
    "fix6:", n.toFixed(6)
  );
}

const precNums = [0, -0, 0.00012345, 1.2345, 123456.789, 9.999, 1e-6, 1e-7, 1e20, NaN, Infinity];
for (const n of precNums) {
  const label = Object.is(n, -0) ? "-0" : String(n);
  console.log(
    "prec", label,
    "p1:", n.toPrecision(1),
    "p3:", n.toPrecision(3),
    "p6:", n.toPrecision(6),
    "undef:", n.toPrecision()
  );
}

const expNums = [0, -0, 1, 123.456, 0.00456, -987654321, 1e-100, 1e100, NaN, -Infinity];
for (const n of expNums) {
  const label = Object.is(n, -0) ? "-0" : String(n);
  console.log(
    "exp", label,
    "e0:", n.toExponential(0),
    "e3:", n.toExponential(3),
    "undef:", n.toExponential()
  );
}

// RangeError checks
for (const [name, fn] of [
  ["toFixed(-1)", () => (1).toFixed(-1)],
  ["toFixed(101)", () => (1).toFixed(101)],
  ["toPrecision(0)", () => (1).toPrecision(0)],
  ["toPrecision(101)", () => (1).toPrecision(101)],
  ["toExponential(-1)", () => (1).toExponential(-1)],
  ["toExponential(101)", () => (1).toExponential(101)],
]) {
  try {
    fn();
    console.log(name, "no-throw");
  } catch (e) {
    console.log(name, e instanceof RangeError);
  }
}

// Rounding half-away-from-zero vs IEEE representation
console.log("round:", (0.1 + 0.2).toFixed(17), (1.25).toFixed(1), (1.35).toFixed(1), (-0.0001).toFixed(2));

// Additional precision/fixed formatting for powers of ten and negative values
const powers = [-1e-6, -1e-7, -1e6, -1e20, 99.999, 0.0000999];
for (const p of powers) {
  console.log("pow:", p, p.toFixed(4), p.toPrecision(4), p.toExponential(2));
}
