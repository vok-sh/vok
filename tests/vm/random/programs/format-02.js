// Number.prototype.toString(radix), parseInt, parseFloat, and Number predicates.
const bases = [2, 8, 10, 16, 36];
const vals = [0, -0, 1, -1, 42, 255, -255, 65535, 9007199254740991, 0.5, 0.25, -3.75, NaN, Infinity, -Infinity];

for (const v of vals) {
  const label = Object.is(v, -0) ? "-0" : String(v);
  const parts = bases.map((b) => `b${b}=${v.toString(b)}`);
  console.log(label, parts.join(" "));
}

// Invalid radix throws RangeError
for (const bad of [1, 37, 0, -2, 100]) {
  try {
    (10).toString(bad);
    console.log("bad-radix:", bad, "ok");
  } catch (e) {
    console.log("bad-radix:", bad, e instanceof RangeError);
  }
}

// parseInt edge cases
const intCases = [
  ["42", undefined],
  ["  -0x1f", undefined],
  ["0x10", 16],
  ["010", undefined],
  ["010", 8],
  ["101101", 2],
  ["zz", 36],
  ["123abc", 10],
  ["", 10],
  ["+0", 10],
  ["-0", 10],
  ["Infinity", 10],
];
for (const [s, r] of intCases) {
  const res = r === undefined ? parseInt(s) : parseInt(s, r);
  console.log("parseInt:", JSON.stringify(s), r, Object.is(res, -0) ? "-0" : res);
}

// parseFloat edge cases
const floatCases = ["3.14", " -0.0 ", ".5", "1e-3", "1.5e+2xyz", "Infinity", "-Infinity", "NaN", "0x10", ""];
for (const s of floatCases) {
  const res = parseFloat(s);
  console.log("parseFloat:", JSON.stringify(s), Object.is(res, -0) ? "-0" : res);
}

// Predicates
const check = [0, -0, 42, 3.14, NaN, Infinity, -Infinity, Number.MAX_SAFE_INTEGER, Number.MAX_SAFE_INTEGER + 1, "42", null];
for (const x of check) {
  console.log(
    "pred:", String(x),
    Number.isFinite(x),
    Number.isNaN(x),
    Number.isInteger(x),
    Number.isSafeInteger(x)
  );
}

// Numeric coercion via Number(), unary +, and hex/binary/octal strings
const strNums = ["", "   ", "0b1010", "0o77", "0xFF", " 12.5 ", "Infinity", "-Infinity", "1e3", "12px"];
for (const s of strNums) {
  const n = Number(s);
  console.log("coerce:", JSON.stringify(s), Object.is(n, -0) ? "-0" : n, +s);
}
