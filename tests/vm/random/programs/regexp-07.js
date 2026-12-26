// Complex replace, replaceAll, split, and backtracking/quantifier edge cases.
// Lazy vs greedy quantifiers
const s = "<a>first</a><b>second</b><c>third</c>";
console.log("greedy:", s.match(/<.*>/)[0]);
console.log("lazy:", s.match(/<.*?>/g).join("|"));

// Replacement special patterns: $$, $&, $`, $', $1, $01
const rSrc = "foo-123-bar";
console.log("$$:", rSrc.replace(/(\d+)/, "$$$1"));
console.log("$&:", rSrc.replace(/\d+/, "[$&]"));
console.log("$`:", rSrc.replace(/\d+/, "<$`>"));
console.log("$':", rSrc.replace(/\d+/, "<$'>"));

// replaceAll with global regex vs string vs non-global regex (throws TypeError)
console.log("replaceAll-str:", "a.b.c".replaceAll(".", "-"));
console.log("replaceAll-re:", "a1b2c3".replaceAll(/\d/g, "#"));
try {
  "abc".replaceAll(/a/, "x");
  console.log("replaceAll-nog:ok");
} catch (e) {
  console.log("replaceAll-nog:", e instanceof TypeError);
}

// String.prototype.split with capturing groups, undefined captures, and limit
console.log("split-cap:", "a1b22c".split(/(\d+)/).join("|"));
console.log("split-opt:", "a,b;c".split(/(?:(,)|(;))/).map((x) => String(x)).join("|"));
console.log("split-lim:", "a,b,c,d".split(/,/, 2).join("|"));
console.log("split-lim0:", "a,b".split(/,/, 0).length);
console.log("split-empty:", "abc".split(/(?:)/).join("-"));

// Capture group reset on quantifier repetition
const resetRe = /(?:(a)|(b))+/;
const rm = resetRe.exec("ab");
console.log("reset:", rm[0], String(rm[1]), String(rm[2]));

// Empty match in loop quantifier does not infinite-loop
const emptyLoop = /(a*)*/.exec("aaa");
console.log("emptyLoop:", emptyLoop[0], emptyLoop[1]);

const emptyOpt = /(?:a|){2,4}/.exec("a");
console.log("emptyOpt:", JSON.stringify(emptyOpt[0]));

// Word boundaries \b and \B
console.log("bounds:", "foo bar_baz 42!".match(/\b\w+\b/g).join(","));
console.log("nonbounds:", "foobar".replace(/\B/g, "."));

// Backtracking with nested quantifiers and alternation order
console.log("alt-order:", /(?:ab|a)b/.exec("ab")[0], /(?:a|ab)b/.exec("ab")[0]);
console.log("opt-backtrack:", /^(a+)(a+)$/.exec("aaaa").slice(1).join("|"));
console.log("lazy-backtrack:", /^(a+?)(a+)$/.exec("aaaa").slice(1).join("|"));

// Replace with function returning special $ sequences (must not be re-interpreted)
const dollarOut = "abc".replace(/b/, () => "$&-$1-$$");
console.log("fn-dollar:", dollarOut);

// Split on regex matching at start and end of string
console.log("edge-split:", ",a,b,".split(/,/).map((x) => JSON.stringify(x)).join("|"));
console.log("empty-str-split:", "".split(/,/).length, "".split(/(?:)/).length);

// Nested optional captures with non-participating groups
const nestedOpt = /^(?:(a)|(b)(c)?)?d$/;
console.log("nestedOpt:", nestedOpt.exec("bd").slice(1).map((x) => String(x)).join(","));
console.log("nestedOpt2:", nestedOpt.exec("d").slice(1).map((x) => String(x)).join(","));
