// A pattern without the u flag cuts a character above U+FFFF in two; the halves keep their values.
const hex = (v) => typeof v === "string" ? v.split("").map((c) => c.charCodeAt(0).toString(16)).join(".") : Array.isArray(v) ? v.map(hex) : v; const t = "a\u{1F600}b";
console.log(hex(t.match(/./g)), hex(t.match(/./gu)), hex([.../[\ud83d]/g[Symbol.matchAll](t)].map((m) => m[0])), hex(/(.)(.)b/.exec(t)), hex(t.split(/(?:)/)));
console.log(hex(t.replace(/[\ude00]/, "-")), hex(t.replace(/./g, (c) => c)), t.replace(/./g, "$&") === t, hex(t.replace(/[\ud83d]/, "$`|$'")), t.indexOf("\ude00"), t.includes("\ud83d"), t.indexOf("\ud83d", 2));
console.log(hex("\ud83d".replace("x", "$&")), hex("x\ud83d".replace("x", "[$&$`$'$$$1]")), hex("\ud83d".anchor('"\ude00')), hex(Int8Array.of(1, 2).join("\ud83d")), hex(new RegExp("\ud83d").source), hex(String(/[\ud83d]/)));
console.log("abc".replaceAll("", "-"), "abc".replaceAll("", (m, i) => i), "aXbX".replaceAll("X", "$&$&"), "aXbX".replace("X", "$'"), Object.prototype.toString.call("a".matchAll(/a/g)), "a".matchAll(/a/g));
