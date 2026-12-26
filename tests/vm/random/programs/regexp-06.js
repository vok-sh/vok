// Unicode (u) flag: astral code points, property escapes, surrogate pairs, case folding.
const emoji = "A😀B🚀C";
console.log("len:", emoji.length);
console.log("dot-no-u:", emoji.match(/./g).length);
console.log("dot-u:", emoji.match(/./gu).length);

// Code point escape \u{...}
const rocket = /\u{1F680}/u;
console.log("rocket:", rocket.test(emoji), emoji.search(rocket));

// Unicode property escapes
const mixed = "Hello 123 Ελληνικά 日本語 456!";
console.log("letters:", mixed.match(/\p{Letter}+/gu).join("|"));
console.log("numbers:", mixed.match(/\p{Number}+/gu).join("|"));
console.log("greek:", mixed.match(/\p{Script=Greek}+/gu).join("|"));
console.log("non-ascii:", "abcéüñ123".match(/\P{ASCII}+/gu).join("|"));

// Unicode case-insensitive folding (Kelvin sign, long s, sharp s)
console.log("kelvin:", /k/iu.test("\u212A"), /K/iu.test("\u212A"));
console.log("long-s:", /s/iu.test("\u017F"));

// Quantifiers and character classes over astral code points
const astralRange = /[\u{1F600}-\u{1F64F}]/gu;
console.log("faces:", "😀🚀😁🎉😂".match(astralRange).join(""));

// Zero-length match advancement with astral characters under u flag
const zeroU = /(?=.)/gu;
const positions = [];
let m;
const sample = "a😀b";
while ((m = zeroU.exec(sample)) !== null) {
  positions.push(m.index);
  if (m[0].length === 0) {
    // Advance properly by code point
    const cp = sample.codePointAt(zeroU.lastIndex);
    zeroU.lastIndex += cp > 0xFFFF ? 2 : 1;
  }
}
console.log("zeroPos:", positions.join(","));

// String.prototype.matchAll handles empty matches over astral characters automatically
const autoPos = [...sample.matchAll(/(?:)/gu)].map((x) => x.index);
console.log("autoPos:", autoPos.join(","));

// Negated character classes over astral characters under u flag
const nonEmoji = /[^\u{1F600}-\u{1F64F}]+/gu;
console.log("nonEmoji:", "hi😀there😁!".match(nonEmoji).join("|"));

// Unicode General_Category and Binary properties
console.log("punct:", "a,b;c!d?".match(/\p{Punctuation}/gu).join(""));
console.log("ws:", "a\tb\u00A0c\nd".split(/\p{White_Space}+/u).join("|"));
console.log("hex:", "0x1A2f_zz".match(/\p{ASCII_Hex_Digit}+/gu).join(","));

// Lone surrogate matching under u flag vs non-u flag
const lone = "a\uD800b";
console.log("lone-u:", /\uD800/u.test(lone), /\u{D800}/u.test(lone));
console.log("pair-u:", /\uD83D/u.test("😀"), /\uD83D/.test("😀"));

// Case-insensitive astral matching (Deseret alphabet)
const deseretUpper = "\u{10400}";
const deseretLower = "\u{10428}";
console.log("deseret:", new RegExp(deseretUpper, "iu").test(deseretLower));
