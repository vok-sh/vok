for (const t of [0, 1.7e12, 1710054000000, 1710057600000, 1730613600000, 1730617200000, 1e11, 4e12]) { const d = new Date(t); console.log(d.toString(), d.getTimezoneOffset(), d.getHours()); }
for (const text of ["2024-03-10T02:30", "2024-11-03T01:30", "2026-07-01T00:00", "Jul 1, 2026 5:00 PM"]) console.log(text, new Date(text).getTime());
const d = new Date(2024, 2, 9, 2, 30); d.setDate(10); console.log(d.toISOString(), d.toString());
