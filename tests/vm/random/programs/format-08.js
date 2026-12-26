// Text table & CSV/Markdown formatter using String padding, repeat, and alignment.
const rows = [
  { name: "alpha", count: 12, rate: 0.985, cost: 14.5 },
  { name: "beta-long-service", count: 1024, rate: 0.42, cost: 1250.75 },
  { name: "gamma", count: 0, rate: 1.0, cost: 0 },
  { name: "delta", count: 55, rate: 0.1234, cost: -8.2 },
];

const columns = [
  { key: "name", title: "Service", align: "left", fmt: (v) => v },
  { key: "count", title: "Count", align: "right", fmt: (v) => String(v) },
  { key: "rate", title: "Rate", align: "right", fmt: (v) => (v * 100).toFixed(1) + "%" },
  { key: "cost", title: "Cost", align: "right", fmt: (v) => (v < 0 ? "-$" + (-v).toFixed(2) : "$" + v.toFixed(2)) },
];

function renderTable(data, cols) {
  const formatted = data.map((row) => cols.map((c) => c.fmt(row[c.key])));
  const widths = cols.map((c, i) => {
    let w = c.title.length;
    for (const r of formatted) {
      if (r[i].length > w) w = r[i].length;
    }
    return w;
  });

  const padCell = (text, w, align) =>
    align === "right" ? text.padStart(w, " ") : text.padEnd(w, " ");

  const lines = [];
  lines.push("| " + cols.map((c, i) => padCell(c.title, widths[i], c.align)).join(" | ") + " |");
  lines.push(
    "| " +
      cols
        .map((c, i) => (c.align === "right" ? "-".repeat(widths[i] - 1) + ":" : ":" + "-".repeat(widths[i] - 1)))
        .join(" | ") +
      " |"
  );
  for (const r of formatted) {
    lines.push("| " + cols.map((c, i) => padCell(r[i], widths[i], c.align)).join(" | ") + " |");
  }
  return lines.join("\n");
}

console.log(renderTable(rows, columns));

// CSV escaping
function escapeCsv(val) {
  const s = String(val);
  if (s.includes(",") || s.includes('"') || s.includes("\n")) {
    return '"' + s.replace(/"/g, '""') + '"';
  }
  return s;
}

const csvRows = [
  ["id", "note", "val"],
  [1, "plain", 10],
  [2, "has, comma", 20],
  [3, 'has "quote"', 30],
];
for (const r of csvRows) {
  console.log("csv:", r.map(escapeCsv).join(","));
}
