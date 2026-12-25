// The $ forms of replace, the groups that split keeps, what Number reads, and the white space trim removes.
function show(name, x) { console.log(name + " " + JSON.stringify(x)); }
for (const s of ["1+2-3", "", "+", "a", "+a-", "abc"]) { show("sp " + s, s.split(/([+-])/).join("|")); show("sp2 " + s, s.split(/(a)|(b)/).join("|")); show("sp3 " + s, s.split(/(?:)/).join("|")); show("sp4 " + s, s.split(/(x*)/).join("|")); }
for (const r of ["$$5", "$&$&", "$1", "$0", "$2", "$10", "[$`]", "[$']", "$<n>", "$", "a$", "$x", "$$$$", "$$1"]) {
    show("rs " + r, "the cost is".replace("cost", r)); show("ra " + r, "a cost, cost".replaceAll("cost", r));
    show("rx " + r, "the cost is".replace(/c(o)(s)t/, r)); show("rg " + r, "a cost, cost".replace(/c(o)st/g, r)); show("rn " + r, "a cost".replace(/c(?<n>o)st/, r)); show("re " + r, "ab".replaceAll("", r));
}
for (const n of ["0x1f", "0X1F", "0b101", "0o17", "0b2", "0x", "-0x1f", "+0x1f", "Infinity", "-Infinity", "+Infinity", "infinity", "", "  ", " 12 ", "\u00a012\ufeff", "1e3", "1e", ".5", "5.", ".", "+", "-", "1_000", "0x1fffffffffffffffff", "0b11111111111111111111111111111111111111111111111111111111111111111", "12px", "NaN", "00012", "1e400", "-0"]) { show("nu " + n, String(Number(n)) + " " + String(1 / Number(n))); }
for (const w of ["\ufeff", "\u00a0", "\u1680", "\u2003", "\u2028", "\u2029", "\u202f", "\u205f", "\u3000", "\t", "\u000b", "\u000c", "\u0085", "\u200b", "\u180e", "\u001f"]) { const t = w + "a" + w + "b" + w; show("tr", t.trim().length + " " + t.trimStart().length + " " + t.trimEnd().length + " " + (w + w).trim().length); }
