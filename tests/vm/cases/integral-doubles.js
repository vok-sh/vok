// An integer that a loop of divisions made joins a text in compiled code.
function digits(d) { const n = d.length; let text = "", w = d[0]; for (; w % 10 === 0;) w /= 10; return text + w; }
function left(d) { const n = d.length; let w = d[0]; for (; w % 10 === 0;) w /= 10; return w + "!"; }
const seen = [];
for (const f of [digits, left]) { for (const n of [1, 1, 1, -100, 2, 1000, -1, 20]) { seen.push(f([n])); } }
for (let i = 0; i < 3000; i++) { digits([7]); left([7]); }
for (const f of [digits, left]) { for (const n of [-100, 1000, 30, 5]) { seen.push(f([n])); } }
console.log(seen.join(" "));
