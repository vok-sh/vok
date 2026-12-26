// RegExp d flag (hasIndices), dotAll (s), and multiline (m) flags.
const re = /(?<key>[a-z]+)=(?<val>\d+)/dg;
const input = "width=120 height=80 depth=15";

console.log("hasIndices:", re.hasIndices, "flags:", re.flags);
for (const m of input.matchAll(re)) {
  const idx = m.indices;
  console.log(
    m[0],
    "full:", idx[0].join(".."),
    "g1:", idx[1].join(".."),
    "g2:", idx[2].join(".."),
    "key:", idx.groups.key.join(".."),
    "val:", idx.groups.val.join("..")
  );
}

// Unmatched optional group has undefined in indices
const optIdx = /(?<a>foo)?(?<b>bar)/d.exec("bar");
console.log("optIdx:", optIdx.indices[1], optIdx.indices[2].join(".."), optIdx.indices.groups.a, optIdx.indices.groups.b.join(".."));

// dotAll (s) flag matches newlines
const multi = "start\nmiddle\nend";
console.log("no-s:", /start.*end/.test(multi));
console.log("with-s:", /start.*end/s.test(multi));
console.log("s-prop:", /a/s.dotAll, /a/.dotAll);

// Multiline (m) flag anchors
const lines = "alpha\nbeta\ngamma";
console.log("m-start:", lines.match(/^\w+/gm).join(","));
console.log("m-end:", lines.match(/\w+$/gm).join(","));
console.log("no-m:", lines.match(/^\w+/g).join(","));

// Dynamic RegExp construction from another RegExp with overridden flags
const orig = /hello/gi;
const clone = new RegExp(orig, "my");
console.log("clone:", clone.source, clone.flags, clone.ignoreCase, clone.sticky, clone.multiline);

// Escaping and source property
const slashRe = new RegExp("a/b", "g");
console.log("source:", slashRe.source, slashRe.toString());

// Nested capturing groups with d flag (hasIndices)
const nestedRe = /((?<outer>[a-z]+)-(?<inner>\d+))/d;
const nm = nestedRe.exec("prefix foo-42 suffix");
console.log("nested0:", nm.indices[0].join(".."), "nested1:", nm.indices[1].join(".."));
console.log("nested-groups:", nm.indices.groups.outer.join(".."), nm.indices.groups.inner.join(".."));

// Multiline with CRLF line endings
const crlf = "first\r\nsecond\r\nthird";
console.log("crlf-start:", crlf.match(/^\w+/gm).join(","));
console.log("crlf-end:", crlf.match(/\w+$/gm).join(","));

// dotAll with Unicode line separators U+2028 and U+2029
const uSep = "a\u2028b\u2029c";
console.log("uSep-no-s:", /^a.b.c$/.test(uSep));
console.log("uSep-with-s:", /^a.b.c$/s.test(uSep));

// Quantified group indices report last matched span
const qm = /([a-z])+/d.exec("xyz");
console.log("quant-idx:", qm[1], qm.indices[1].join(".."));
