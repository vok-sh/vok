// Intl-free numeric formatters: grouping, currency, percentages, SI units, bytes.
function groupInt(intStr, sep = ",") {
  let out = "";
  let count = 0;
  for (let i = intStr.length - 1; i >= 0; i--) {
    if (count > 0 && count % 3 === 0) out = sep + out;
    out = intStr[i] + out;
    count++;
  }
  return out;
}

function formatNumber(n, decimals = 2, sep = ",", dec = ".") {
  if (!Number.isFinite(n)) return String(n);
  const neg = n < 0 || Object.is(n, -0);
  const abs = Math.abs(n);
  const fixed = abs.toFixed(decimals);
  const [iPart, fPart] = fixed.split(".");
  const grouped = groupInt(iPart, sep);
  const sign = neg && Number(fixed) !== 0 ? "-" : "";
  return fPart !== undefined ? sign + grouped + dec + fPart : sign + grouped;
}

function formatCurrency(n, symbol = "$", decimals = 2) {
  if (!Number.isFinite(n)) return String(n);
  const neg = n < 0;
  const body = formatNumber(Math.abs(n), decimals);
  return (neg ? "-" : "") + symbol + body;
}

function formatBytes(bytes) {
  if (bytes === 0) return "0 B";
  const neg = bytes < 0;
  let v = Math.abs(bytes);
  const units = ["B", "KiB", "MiB", "GiB", "TiB"];
  let u = 0;
  while (v >= 1024 && u < units.length - 1) {
    v /= 1024;
    u++;
  }
  const num = u === 0 ? String(v) : v.toFixed(v < 10 ? 2 : 1);
  return (neg ? "-" : "") + num + " " + units[u];
}

function formatSI(n) {
  if (n === 0) return "0";
  const neg = n < 0;
  const abs = Math.abs(n);
  const prefixes = [
    [1e9, "G"],
    [1e6, "M"],
    [1e3, "k"],
    [1, ""],
    [1e-3, "m"],
    [1e-6, "u"],
  ];
  for (const [scale, sym] of prefixes) {
    if (abs >= scale) {
      const scaled = abs / scale;
      return (neg ? "-" : "") + scaled.toFixed(scaled >= 100 ? 0 : 2) + sym;
    }
  }
  return n.toExponential(2);
}

for (const x of [0, -0, 42, -1234.5, 9876543.219, 0.004, -0.001]) {
  console.log("num:", formatNumber(x, 2), "eu:", formatNumber(x, 2, ".", ","), "usd:", formatCurrency(x));
}
for (const b of [0, 512, 1024, 1536, 1048576, 5368709120, -2048]) {
  console.log("bytes:", b, "->", formatBytes(b));
}
for (const v of [0, 0.000045, 0.0123, 45.6, 12500, 3450000, -7800000000]) {
  console.log("si:", v, "->", formatSI(v));
}
