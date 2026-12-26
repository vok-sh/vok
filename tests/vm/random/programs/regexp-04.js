// RegExp v flag (unicodeSets): set subtraction, intersection, nested classes, properties of strings.
function runVTests() {
  // Set subtraction [--]: ASCII letters except vowels
  const consonant = /[[a-z]--[aeiou]]/v;
  const chars = ["a", "b", "e", "k", "u", "z", "1"];
  console.log("consonant:", chars.map((c) => c + ":" + consonant.test(c)).join(" "));

  // Set intersection [&&]: hex digits that are also ASCII letters
  const hexLetter = /[[0-9a-fA-F]&&[a-zA-Z]]/v;
  console.log("hexLetter:", "0aF9gZ".split("").map((c) => hexLetter.test(c) ? c : ".").join(""));

  // Unicode property intersection with ASCII
  const asciiDigit = /[\p{Decimal_Number}&&\p{ASCII}]/v;
  console.log("asciiDigit:", asciiDigit.test("5"), asciiDigit.test("\u0665"), asciiDigit.test("a"));

  // Unicode property subtraction: Greek letters minus lowercase
  const upperGreek = /[\p{Script=Greek}--\p{Lowercase_Letter}]/v;
  console.log("upperGreek:", upperGreek.test("Ω"), upperGreek.test("ω"), upperGreek.test("A"));

  // String literals in character class \q{...}
  const tokens = /[\q{ch|ll|rr}[a-z]]/gv;
  console.log("digraphs:", "chillar".match(tokens).join("-"));

  // Nested character classes with subtraction of strings
  const noBad = /[\q{foo|bar|baz}--\q{bar}]/gv;
  console.log("noBad:", "foo bar baz".match(noBad).join(","));

  // Flag properties
  console.log("flags:", consonant.unicodeSets, consonant.unicode, consonant.flags);

  // Case-insensitive v flag with negated class
  const ciV = /[^a-z]/iv;
  console.log("ciV:", ciV.test("A"), ciV.test("z"), ciV.test("5"), ciV.test("_"));

  // Incompatible u and v flags must throw SyntaxError
  try {
    new RegExp("a", "uv");
    console.log("uv:no-throw");
  } catch (e) {
    console.log("uv:", e instanceof SyntaxError);
  }

  // Dynamic RegExp with v flag: union minus intersection
  const nonAsciiWord = new RegExp("[\\p{Letter}--\\p{ASCII}]", "gv");
  console.log("nonAscii:", "abc éñ Ω 123".match(nonAsciiWord).join(","));

  // Double-negated and nested classes
  const digitsOnly = /[[0-9a-z]--[a-z]]/gv;
  console.log("digitsOnly:", "a1b2c3d4".match(digitsOnly).join(""));

  // v flag with replace and matchAll
  const vowelsRemoved = "hello world".replace(/[[a-z]--[^aeiou]]/gv, "*");
  console.log("vowelsRemoved:", vowelsRemoved);

  const pairRe = /[\q{ab|cd|ef}]/gv;
  const pairs = [...("ab xx cd yy ef".matchAll(pairRe))].map((m) => m[0] + "@" + m.index);
  console.log("pairs:", pairs.join(","));
}

runVTests();
