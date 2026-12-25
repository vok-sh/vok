// The last characters of Unicode, and lone surrogates, written and escaped.
const p = String.fromCharCode(0xDBFF, 0xDFFF); console.log(p === "\uDBFF\uDFFF", p === "\u{10FFFF}", p === "􏿿", "􏿿".length, `􏿿` === p, String.raw`􏿿` === p, /^􏿿$/u.test(p));
console.log("\u{10F800}".codePointAt(0).toString(16), "\uDBFE\uDC00".codePointAt(0).toString(16), "\uDBFF".charCodeAt(0).toString(16), "\uDFFF".length, ("\uDBFF" + "\uDFFF") === p, "\u{10F7FF}".charCodeAt(1).toString(16));
