// Positive and negative lookbehind assertions, variable-length and capturing.
const prices = "USD$12.50 EUR€9.99 $45.00 -$8.25 GBP£30 $0.99";

// Positive lookbehind for dollar amounts not preceded by minus
const posDollars = prices.match(/(?<!-)(?<=\$)\d+\.\d{2}/g);
console.log("posDollars:", posDollars.join(","));

// Negative lookbehind for numbers not preceded by $ or € or £ or digit or dot
const standalone = "a100 $200 300 €400 500.5".match(/(?<![$€£\d.])\d+(?![\d.])/g);
console.log("standalone:", standalone.join(","));

// Variable-length lookbehind with alternation and quantifiers
const sentences = [
  "prefix_alpha_target",
  "prefix_beta123_target",
  "other_alpha_target",
  "prefix__target",
];
const varLb = /(?<=prefix_[a-z0-9]+_)target/;
for (const s of sentences) {
  console.log("varLb:", s, varLb.test(s));
}

// Capturing group inside lookbehind (evaluates right-to-left)
const capLb = /(?<=(\d+))(\d+)/.exec("12345");
console.log("capLb:", capLb[0], capLb[1], capLb[2]);

// Lookbehind with backreference inside lookbehind (right-to-left order)
const revBackref = /(?<=\1([a-z]))X/.exec("aaX");
console.log("revBackref:", revBackref ? revBackref[0] + ":" + revBackref[1] : "null");

// Lookbehind combined with lookahead to insert thousand separators
function addCommas(numStr) {
  return numStr.replace(/(?<=\d)(?=(\d{3})+(?!\d))/g, ",");
}
console.log("commas:", addCommas("1234567890"), addCommas("42"), addCommas("1000"));

// Lookbehind in split (camelCase splitter)
const camel = "parseHTMLDocumentToJSONString";
const parts = camel.split(/(?<=[a-z])(?=[A-Z])|(?<=[A-Z])(?=[A-Z][a-z])/);
console.log("camel:", parts.join("-"));

// Case-insensitive lookbehind
const ciLb = /(?<=foo)\d+/gi;
console.log("ciLb:", "FOO12 foo34 Bar56 FoO78".match(ciLb).join(","));

// Negative lookbehind at start of string
const startLb = /(?<!foo)bar/g;
console.log("startLb:", "bar foobar xbar".replace(startLb, "BAR"));

// Lookbehind with alternation of varying lengths
const altLb = /(?<=cat|horse|ox)\d+/g;
console.log("altLb:", "cat1 dog2 horse33 ox4 fox5".match(altLb).join(","));

// Lookbehind with exec and lastIndex advancement
const stepRe = /(?<=[a-z])\d/g;
const stepStr = "a1b2c3 4d5";
const hits = [];
let m;
while ((m = stepRe.exec(stepStr)) !== null) {
  hits.push(`${m[0]}@${m.index}`);
}
console.log("stepHits:", hits.join(","));

// Nested lookbehind
const nestedLb = /(?<=(?<!x)ab)c/g;
console.log("nestedLb:", "abc xabc yabc".replace(nestedLb, "C"));
