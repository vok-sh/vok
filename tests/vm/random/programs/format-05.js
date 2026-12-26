// Date calendar arithmetic: leap years, rollovers, setters, and ISO Date.parse.
function isLeap(year) {
  return new Date(Date.UTC(year, 1, 29)).getUTCMonth() === 1;
}

for (const y of [1900, 1996, 2000, 2023, 2024, 2100, 2400]) {
  console.log("leap", y, isLeap(y));
}

// Month & day rollovers
const cases = [
  Date.UTC(2026, 0, 32),      // Jan 32 -> Feb 1
  Date.UTC(2026, 1, 29),      // Feb 29 2026 -> Mar 1
  Date.UTC(2024, 1, 29),      // Feb 29 2024 -> Feb 29
  Date.UTC(2026, 12, 1),      // Month 12 -> Jan 2027
  Date.UTC(2026, -1, 15),     // Month -1 -> Dec 2025
  Date.UTC(2026, 2, 0),       // Mar 0 -> Feb 28
  Date.UTC(2024, 2, 0),       // Mar 0 2024 -> Feb 29
  Date.UTC(2026, 0, 1, 25, 61, 61, 1001),
];
for (const ms of cases) {
  console.log("roll:", new Date(ms).toISOString());
}

// Chained UTC setters
const d = new Date(Date.UTC(2026, 0, 31, 10, 20, 30, 400));
d.setUTCMonth(1); // Jan 31 -> Feb 31 -> Mar 3
console.log("setMonth:", d.toISOString());
d.setUTCDate(0);  // Mar 0 -> Feb 28
console.log("setDate0:", d.toISOString());
d.setUTCHours(23, 59, 59, 999);
console.log("setHours:", d.toISOString());
d.setUTCMilliseconds(1000);
console.log("setMs+1:", d.toISOString());

// ISO 8601 Date.parse strings
const isoStrings = [
  "2026-06-15",
  "2026-06-15T14:30:00Z",
  "2026-06-15T14:30:00.123Z",
  "2026-06-15T16:30:00+02:00",
  "2026-06-15T09:30:00-05:00",
  "1970-01-01T00:00:00.000Z",
  "not-a-date",
];
for (const s of isoStrings) {
  const ms = Date.parse(s);
  console.log("parse:", s, Number.isNaN(ms) ? "NaN" : new Date(ms).toISOString());
}

// Days between two UTC dates
function daysBetween(aIso, bIso) {
  return Math.round((Date.parse(bIso) - Date.parse(aIso)) / 86400000);
}
console.log("diff:", daysBetween("2024-01-01", "2025-01-01"), daysBetween("2025-01-01", "2026-01-01"));

// Add months clamping to end of month (common calendar helper)
function addMonthsUTC(iso, months) {
  const src = new Date(Date.parse(iso));
  const targetMonth = src.getUTCMonth() + months;
  const res = new Date(Date.UTC(src.getUTCFullYear(), targetMonth, 1));
  const lastDay = new Date(Date.UTC(res.getUTCFullYear(), res.getUTCMonth() + 1, 0)).getUTCDate();
  res.setUTCDate(Math.min(src.getUTCDate(), lastDay));
  return res.toISOString().slice(0, 10);
}
console.log("addM:", addMonthsUTC("2026-01-31", 1), addMonthsUTC("2024-01-31", 1), addMonthsUTC("2026-03-31", -1));
