interface Row { id: number; at: Date; end?: Date }
const d = new Date(2026, 1, 3, 4, 5, 6, 789);
console.log(d.getFullYear(), d.getMonth(), d.getDate(), d.getDay(), d.getHours(), d.getMinutes(), d.getSeconds(), d.getMilliseconds());
console.log(d.toString(), "|", d.toDateString(), "|", d.toTimeString(), "|", d.toUTCString(), "|", d.toISOString());
console.log(d.getTimezoneOffset(), `${d}`, String(d));
console.log(new Date(0).toISOString(), new Date(d).getTime() === d.getTime(), new Date(d.getTime() + 86400000).getDate());
const alias = d; alias.setDate(31); console.log(d.toISOString(), d.setMonth(0), d.setHours(25, 61), d.toISOString());
d.setUTCFullYear(2024, 1, 29); console.log(d.toISOString()); d.setFullYear(2025); console.log(d.toISOString());
d.setMinutes(1); d.setSeconds(2, 3); d.setMilliseconds(4); d.setTime(d.getTime() + 0.5); console.log(d.getTime());
console.log(Date.UTC(2026, 0), Date.UTC(99, 11, 31, 23, 59, 59, 999), Date.parse("2026-02-03"), Date.parse("nonsense"));
for (const text of ["2026-02-03T04:05", "2024-03-10T02:30", "2024-11-03T01:30", "2026-02-03T04:05Z", "2026-02-30", "2026-13-01", "Feb 3, 2026", "3 Feb 2026 10:00 GMT+0900", "2026/02/03", "Tue, 03 Feb 2026 04:05:06 GMT", "2026-02-03T04:05:06.123456Z", "2026-02-03T04:05:06+09:00", ""]) {
  const t = new Date(text); console.log(text, Number.isNaN(t.getTime()), t.getTime(), t.toString());
}
const held: { at: Date } = { at: d }; console.log(d, [d], held, new Date("x"));
const row: Row = { id: 1, at: new Date(1000) };
console.log(row, JSON.stringify(row), JSON.stringify([new Date(5)]), JSON.stringify(new Date(6)));
console.log(row.at < d, row.at > d, row.at <= row.at, d >= row.at);
try { new Date(NaN).toISOString(); } catch (e) { console.log((e as Error).name, (e as Error).message); }
const days = ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"]; console.log(days[new Date(0).getUTCDay()]);
console.log(new Date(2026, 1, 0).getDate(), new Date(2024, 1, 29).getMonth(), new Date(8.64e15 + 1).getTime(), new Date(-1).toISOString());
const list = [new Date(3), new Date(1), new Date(2)]; list.sort((a, b) => a.getTime() - b.getTime()); console.log(list.map((x) => x.getTime()));
function ago(from: Date, now: Date = new Date(60000)): number { return Math.floor((now.getTime() - from.getTime()) / 1000); }
console.log(ago(new Date(0)), new Date(7).valueOf());
