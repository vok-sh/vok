// Date UTC formatting: toISOString, toUTCString, toJSON, extended years, invalid Date.
const stamps = [
  0,
  Date.UTC(2026, 0, 1, 0, 0, 0, 0),
  Date.UTC(2026, 11, 31, 23, 59, 59, 999),
  Date.UTC(2000, 1, 29, 12, 30, 45, 123),
  Date.UTC(1969, 11, 31, 23, 59, 59, 999),
  Date.UTC(1900, 0, 1, 0, 0, 0, 0),
  Date.UTC(10000, 0, 1, 0, 0, 0, 0),
  Date.UTC(-1, 5, 15, 6, 7, 8, 9),
];

for (const ms of stamps) {
  const d = new Date(ms);
  console.log("ms:", d.getTime());
  console.log("  iso:", d.toISOString());
  console.log("  utc:", d.toUTCString());
  console.log("  json:", JSON.stringify(d));
  console.log(
    "  parts:",
    d.getUTCFullYear(),
    d.getUTCMonth(),
    d.getUTCDate(),
    d.getUTCDay(),
    d.getUTCHours(),
    d.getUTCMinutes(),
    d.getUTCSeconds(),
    d.getUTCMilliseconds()
  );
}

// Two-digit year mapping in Date.UTC (0..99 -> 1900..1999)
console.log("yr99:", new Date(Date.UTC(99, 0, 1)).toISOString());
console.log("yr0:", new Date(Date.UTC(0, 0, 1)).toISOString());
const d0 = new Date(0);
d0.setUTCFullYear(50, 0, 1);
console.log("setFullYr50:", d0.toISOString());

// Invalid Date behavior
const inv = new Date(NaN);
console.log("inv-time:", inv.getTime(), Number.isNaN(inv.valueOf()));
console.log("inv-utc:", inv.toUTCString());
console.log("inv-str:", inv.toString());
console.log("inv-json:", inv.toJSON());
try {
  inv.toISOString();
  console.log("inv-iso:ok");
} catch (e) {
  console.log("inv-iso:", e instanceof RangeError);
}

// Boundary max date (+/- 8.64e15 ms)
const maxD = new Date(8640000000000000);
const minD = new Date(-8640000000000000);
const overD = new Date(8640000000000001);
console.log("max:", maxD.toISOString(), "min:", minD.toISOString(), "over:", Number.isNaN(overD.getTime()));

// Date primitive conversion via Symbol.toPrimitive hints
const dPrim = new Date(Date.UTC(2026, 6, 4, 15, 0, 0));
console.log("prim-num:", +dPrim, dPrim[Symbol.toPrimitive]("number"));
console.log("prim-def-eq-str:", dPrim[Symbol.toPrimitive]("default") === dPrim[Symbol.toPrimitive]("string"));
