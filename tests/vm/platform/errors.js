// The stack of an error names the functions it left: the engine keeps their addresses, wherever the system puts them.
const assert = require("assert");
function inner() { throw new TypeError("x"); }
function outer() { inner(); }
try { outer(); assert(false); } catch (e) { assert(e instanceof TypeError); assert(/inner[^]*outer/.test(e.stack), e.stack); }
assert.throws(() => JSON.parse("[1,"), SyntaxError);
Error.prepareStackTrace = (e, sites) => sites.map((s) => s.getFunctionName());
function named() { return new Error("y").stack; }
assert.strictEqual(named()[0], "named");
assert.strictEqual(process.arch, require("os").arch());
console.log("errors ok");
