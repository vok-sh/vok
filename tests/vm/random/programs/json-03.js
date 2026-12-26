// JSON.parse reviver order, __proto__ handling, escapes, and SyntaxError cases.
const order = [];
const parsed = JSON.parse('{"a":1,"b":{"c":2,"d":[3,4]},"drop":5}', function (key, value) {
  order.push(key === "" ? "<root>" : key);
  if (key === "drop") return undefined;
  if (typeof value === "number") return value * 10;
  return value;
});
console.log("order:", order.join(","));
console.log("parsed:", JSON.stringify(parsed));

// Reviver deleting array element leaves empty/undefined slot
const arrRes = JSON.parse("[10,20,30]", (k, v) => (k === "1" ? undefined : v));
console.log("arrRes:", arrRes.length, 0 in arrRes, 1 in arrRes, 2 in arrRes, arrRes[0], arrRes[1], arrRes[2]);

// __proto__ in JSON.parse becomes an own data property, not prototype mutation
const protoObj = JSON.parse('{"__proto__":{"polluted":true},"x":1}');
console.log("proto-own:", Object.prototype.hasOwnProperty.call(protoObj, "__proto__"));
console.log("proto-polluted:", protoObj.polluted, ({}).polluted);
console.log("proto-val:", JSON.stringify(protoObj.__proto__));

// Unicode escapes and surrogate pairs
const u = JSON.parse('"\\u0041\\u00e9\\uD83D\\uDE80\\n\\t\\"\\\\"');
console.log("unicode:", JSON.stringify(u), "len:", u.length);

// Duplicate keys: last wins
console.log("dup:", JSON.stringify(JSON.parse('{"a":1,"b":2,"a":3}')));

// Numbers: scientific, negative zero, integers
const nums = JSON.parse('[-0, 0, 1e5, -2.5e-2, 9007199254740991]');
console.log(
  "nums:",
  nums.map((n) => (Object.is(n, -0) ? "-0" : String(n))).join(",")
);

// Invalid JSON must throw SyntaxError
const badCases = [
  "",
  "{a:1}",
  "{'a':1}",
  "[1,2,]",
  '{"a":1,}',
  "01",
  "+1",
  ".5",
  "NaN",
  "Infinity",
  '"unterminated',
  '"raw\nnewline"',
];
for (const bad of badCases) {
  try {
    JSON.parse(bad);
    console.log("bad-ok:", JSON.stringify(bad));
  } catch (e) {
    console.log("bad:", JSON.stringify(bad), e instanceof SyntaxError);
  }
}

// Reviver receiving `this` as holder object and modifying root
const holderLog = [];
const resRoot = JSON.parse('{"x":1,"y":2}', function (k, v) {
  holderLog.push(k + ":" + Object.keys(this).join("+"));
  if (k === "") return { wrapped: v };
  return v;
});
console.log("holder:", holderLog.join(" | "));
console.log("resRoot:", JSON.stringify(resRoot));
