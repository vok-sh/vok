// Sticky (y) flag lexer/tokenizer with lastIndex management.
const TOKEN_SPECS = [
  { type: "WS", re: /\s+/y },
  { type: "NUM", re: /\d+(?:\.\d+)?/y },
  { type: "STR", re: /"(?:\\.|[^"\\])*"/y },
  { type: "ID", re: /[a-zA-Z_]\w*/y },
  { type: "OP", re: /==|!=|<=|>=|[+\-*/=<>(),;{}]/y },
];

function tokenize(src) {
  const tokens = [];
  let pos = 0;
  while (pos < src.length) {
    let matched = false;
    for (const spec of TOKEN_SPECS) {
      spec.re.lastIndex = pos;
      const m = spec.re.exec(src);
      if (m) {
        if (spec.type !== "WS") {
          tokens.push({ type: spec.type, value: m[0], pos });
        }
        pos = spec.re.lastIndex;
        matched = true;
        break;
      }
    }
    if (!matched) {
      throw new Error("Unexpected char '" + src[pos] + "' at " + pos);
    }
  }
  return tokens;
}

const code = 'let total = 42.5 + count * (a >= 10); print("ok\\n");';
const toks = tokenize(code);
console.log("count:", toks.length);
console.log("tokens:", toks.map((t) => `${t.type}(${t.value})`).join(" "));

// Sticky flag lastIndex resets to 0 on failure
const reY = /abc/y;
reY.lastIndex = 3;
console.log("y-hit:", reY.test("xxxabc"), "lastIndex:", reY.lastIndex);
console.log("y-miss:", reY.test("xxxabc"), "lastIndex:", reY.lastIndex);

// Sticky + global combined (gy)
const reGY = /\w+/gy;
const s = "one two  three";
const gyOut = [];
let m;
while ((m = reGY.exec(s)) !== null) {
  gyOut.push(m[0] + "@" + reGY.lastIndex);
}
console.log("gy:", gyOut.join(","), "finalLastIndex:", reGY.lastIndex);

// Sticky with ^ anchor and multiline
const reYM = /^line\d+/my;
const ml = "line1\nline2\nother\nline3";
reYM.lastIndex = 6;
const m2 = reYM.exec(ml);
console.log("ym:", m2 ? m2[0] : "null", "next:", reYM.lastIndex);

// String.prototype.match with sticky vs global-sticky
const r1 = /a/y;
r1.lastIndex = 1;
console.log("match-y:", "ba".match(r1)?.[0], "after:", r1.lastIndex);
const r2 = /a/gy;
console.log("match-gy:", "aabaa".match(r2).join(","));
