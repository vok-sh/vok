// A loop over the units of a long text that has characters above U+FFFF: each step takes the same time.
for (const part of ["😀", "a line with one 😀 in it\n", "가나😀다"]) {
    const s = part.repeat(Math.ceil(300000 / part.length));
    let h = 0;
    for (let i = 0; i < s.length; i++) { h = (h * 31 + s.charCodeAt(i)) % 1000003; }
    for (let i = 0; i < s.length; i++) { if (s[i] === "a") { h++; } }
    for (let i = s.length - 1; i >= 0; i -= 7) { h = (h * 31 + s.charCodeAt(i)) % 1000003; }
    const more = s + "x";
    console.log(s.length, h, more.length, more.at(-1), (more + part).length);
}
// More long texts than the engine keeps places for, read in turn.
const texts = Array.from({ length: 20 }, (_, i) => "😀b".repeat(200 + i));
let sum = 0;
for (let i = 0; i < 600; i++) { for (const t of texts) { if (i < t.length) { sum += t.charCodeAt(i) + t.length; } } }
console.log(sum);
