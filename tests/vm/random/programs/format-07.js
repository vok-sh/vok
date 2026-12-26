// BigInt formatting across radices and fixed-point decimal money ledger.
const bigs = [
  0n,
  1n,
  -1n,
  255n,
  -255n,
  (1n << 64n) - 1n,
  -(1n << 64n),
  123456789012345678901234567890n,
];

for (const b of bigs) {
  console.log(
    "big:",
    b.toString(10),
    "hex:", b.toString(16),
    "bin:", b.toString(2).slice(0, 24),
    "b36:", b.toString(36)
  );
}

// Fixed-point decimal formatter using BigInt (cents with 4 decimal places = 10000 scale)
const SCALE = 10000n;

function parseDecimal(str) {
  const neg = str.startsWith("-");
  const clean = neg ? str.slice(1) : str;
  const [iPart, fPart = ""] = clean.split(".");
  const frac = fPart.padEnd(4, "0").slice(0, 4);
  const val = BigInt(iPart || "0") * SCALE + BigInt(frac);
  return neg ? -val : val;
}

function formatDecimal(val, decimals = 2) {
  const neg = val < 0n;
  const abs = neg ? -val : val;
  const factor = 10n ** BigInt(4 - decimals);
  const rounded = (abs + factor / 2n) / factor;
  const div = 10n ** BigInt(decimals);
  const intPart = rounded / div;
  const fracPart = rounded % div;
  let intStr = intPart.toString();
  let grouped = "";
  for (let i = 0; i < intStr.length; i++) {
    if (i > 0 && (intStr.length - i) % 3 === 0) grouped += ",";
    grouped += intStr[i];
  }
  const sign = neg && rounded !== 0n ? "-" : "";
  return decimals === 0
    ? sign + grouped
    : sign + grouped + "." + fracPart.toString().padStart(decimals, "0");
}

const entries = ["1250.3750", "-49.9950", "1000000.0025", "0.0050", "-0.0040"];
let total = 0n;
for (const e of entries) {
  const v = parseDecimal(e);
  total += v;
  console.log("entry:", e, "->2dp:", formatDecimal(v, 2), "->4dp:", formatDecimal(v, 4));
}
console.log("total:", formatDecimal(total, 2), formatDecimal(total, 4));

// BigInt.asIntN / asUintN formatting
const raw = 0xdeadbeef12345678n;
console.log("u32:", BigInt.asUintN(32, raw).toString(16));
console.log("i32:", BigInt.asIntN(32, raw).toString(10));
console.log("u8:", BigInt.asUintN(8, -1n).toString(16));
