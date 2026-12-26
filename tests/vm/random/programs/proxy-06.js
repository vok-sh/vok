// Well-known string matching symbols: match, matchAll, replace, search, split.
class LiteralMatcher {
  constructor(needle) {
    this.needle = needle;
    this.flags = "g";
  }
  [Symbol.match](str) {
    const idx = str.indexOf(this.needle);
    if (idx === -1) return null;
    return [this.needle, "at:" + idx];
  }
  *[Symbol.matchAll](str) {
    let pos = 0;
    while (true) {
      const idx = str.indexOf(this.needle, pos);
      if (idx === -1) break;
      yield { value: this.needle, index: idx };
      pos = idx + this.needle.length;
    }
  }
  [Symbol.search](str) {
    return str.indexOf(this.needle);
  }
  [Symbol.replace](str, replacement) {
    const parts = str.split(this.needle);
    if (typeof replacement === "function") {
      let out = parts[0];
      let offset = parts[0].length;
      for (let i = 1; i < parts.length; i++) {
        out += replacement(this.needle, offset, str) + parts[i];
        offset += this.needle.length + parts[i].length;
      }
      return out;
    }
    return parts.join(replacement);
  }
  [Symbol.split](str, limit) {
    const parts = str.split(this.needle);
    return limit === undefined ? parts : parts.slice(0, limit);
  }
}

const m = new LiteralMatcher("a.b");
const sample = "x a.b y a.b z a.b";

console.log("match:", JSON.stringify(sample.match(m)));
console.log("matchAll:", [...sample.matchAll(m)].map((r) => r.value + "@" + r.index).join(","));
console.log("search:", sample.search(m), "none".search(m));
console.log("replace-str:", sample.replace(m, "X"));
console.log("replace-fn:", sample.replace(m, (val, off) => `[${val}@${off}]`));
console.log("split:", JSON.stringify(sample.split(m)));
console.log("split-lim:", JSON.stringify(sample.split(m, 2)));

// Symbol.match = false makes a RegExp treated as a plain string in startsWith/includes
const re = /foo/;
re[Symbol.match] = false;
console.log("startsWith-re:", "/foo/bar".startsWith(re));
console.log("includes-re:", "xx/foo/yy".includes(re));

// Custom split with limit 0 and custom replace with no match
console.log("split-0:", JSON.stringify(sample.split(m, 0)));
console.log("replace-none:", "no-needle-here".replace(m, "Z"));

// Custom search object returning negative or positive offset
const customSearch = {
  [Symbol.search](s) {
    return s.length > 5 ? s.length - 2 : -1;
  },
};
console.log("customSearch:", "abcdefg".search(customSearch), "abc".search(customSearch));
