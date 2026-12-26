// Custom Intl-free date/time formatters: strftime, ISO week date, duration formatting.
const MONTHS = ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"];
const DAYS = ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"];

function pad(n, w = 2) {
  return String(n).padStart(w, "0");
}

function strftimeUTC(date, fmt) {
  const map = {
    "%Y": String(date.getUTCFullYear()).padStart(4, "0"),
    "%m": pad(date.getUTCMonth() + 1),
    "%d": pad(date.getUTCDate()),
    "%H": pad(date.getUTCHours()),
    "%M": pad(date.getUTCMinutes()),
    "%S": pad(date.getUTCSeconds()),
    "%L": pad(date.getUTCMilliseconds(), 3),
    "%b": MONTHS[date.getUTCMonth()],
    "%a": DAYS[date.getUTCDay()],
    "%%": "%",
  };
  return fmt.replace(/%[YmdHMSLba%]/g, (tok) => map[tok]);
}

function isoWeekDate(date) {
  const d = new Date(Date.UTC(date.getUTCFullYear(), date.getUTCMonth(), date.getUTCDate()));
  const dayNum = d.getUTCDay() || 7;
  d.setUTCDate(d.getUTCDate() + 4 - dayNum);
  const yearStart = new Date(Date.UTC(d.getUTCFullYear(), 0, 1));
  const weekNo = Math.ceil((((d - yearStart) / 86400000) + 1) / 7);
  return `${d.getUTCFullYear()}-W${pad(weekNo)}-${dayNum}`;
}

function formatDuration(totalMs) {
  const neg = totalMs < 0;
  let rem = Math.abs(totalMs);
  const d = Math.floor(rem / 86400000); rem %= 86400000;
  const h = Math.floor(rem / 3600000); rem %= 3600000;
  const m = Math.floor(rem / 60000); rem %= 60000;
  const s = Math.floor(rem / 1000);
  const ms = rem % 1000;
  const parts = [];
  if (d) parts.push(d + "d");
  if (h) parts.push(h + "h");
  if (m) parts.push(m + "m");
  if (s || parts.length === 0) parts.push(ms ? `${s}.${pad(ms, 3)}s` : `${s}s`);
  return (neg ? "-" : "") + parts.join(" ");
}

const sampleDates = [
  new Date(Date.UTC(2026, 0, 1, 0, 0, 0, 0)),
  new Date(Date.UTC(2026, 2, 15, 9, 5, 3, 42)),
  new Date(Date.UTC(2020, 11, 31, 23, 59, 59, 999)),
  new Date(Date.UTC(2021, 0, 1, 12, 0, 0, 0)),
];

for (const d of sampleDates) {
  console.log("fmt:", strftimeUTC(d, "%a, %d %b %Y %H:%M:%S.%L UTC (100%%)"));
  console.log("wk:", isoWeekDate(d));
}

for (const ms of [0, 500, 1234, 65000, 3661005, 90061000, -45250]) {
  console.log("dur:", ms, "->", formatDuration(ms));
}
