// A number out of every range in a date's text is an invalid date.
const long = "9".repeat(30);
for (const s of ["99999-01-01", `${long}-01-01`, `Jan ${long} 2024`, `1 Jan ${long}`, `1 Jan 2024 ${long}:00:00`, `${long}/1/1`, `1/${long}/2024`, "Jan 32 2024",
    "13/1/2024", "1 Jan 2024 25:00:00", "1 Jan 2024 23:60:00", "1 Jan 2024 23:59:59 GMT", "1/31/2024 GMT", "Sat, 01 Jan 275761 00:00:00 GMT"]) {
    console.log(s.slice(0, 40), Date.parse(s.endsWith("GMT") ? s : `${s} GMT`));
}
for (const n of [8.64e15, 8.64e15 + 1, -8.64e15, 1e300, -1e300, Infinity]) { console.log(n, new Date(n).getTime(), Number.isNaN(new Date(n, 0, 1).getTime())); }
