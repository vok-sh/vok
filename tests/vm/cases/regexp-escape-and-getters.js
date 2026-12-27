console.log("escape-basic:", RegExp.escape("foo.bar+baz?"));
console.log("escape-first-alnum:", RegExp.escape("a1_b"), RegExp.escape("9x"));
console.log("escape-ws:", RegExp.escape(" \t\n\r\f\v\u00a0\u2028\u2029"));
console.log("escape-punct:", RegExp.escape(",-=<>#&!%:;@~'`\"_"));
console.log("escape-len:", RegExp.escape.length, RegExp.escape.name);
try { RegExp.escape(123); console.log("no-throw"); } catch (e) { console.log("non-str:", e.name); }

// flags getter works generically on any object
const order = [];
const custom = {
  get hasIndices() { order.push("d"); return true; },
  get global() { order.push("g"); return 1; },
  get ignoreCase() { order.push("i"); return false; },
  get multiline() { order.push("m"); return true; },
  get dotAll() { order.push("s"); return 0; },
  get unicode() { order.push("u"); return true; },
  get unicodeSets() { order.push("v"); return false; },
  get sticky() { order.push("y"); return "yes"; },
};
const flagsGet = Object.getOwnPropertyDescriptor(RegExp.prototype, "flags").get;
console.log("flags-generic:", flagsGet.call(custom), order.length, flagsGet.name);
try { flagsGet.call(42); console.log("no-throw"); } catch (e) { console.log("flags-prim:", e.name); }

// prototype vs non-RegExp object on source and flag getters
console.log("proto-source:", RegExp.prototype.source, RegExp.prototype.global);
const srcGet = Object.getOwnPropertyDescriptor(RegExp.prototype, "source").get;
const gGet = Object.getOwnPropertyDescriptor(RegExp.prototype, "global").get;
console.log("getter-names:", srcGet.name, gGet.name);
try { srcGet.call({}); console.log("no-throw"); } catch (e) { console.log("src-bad:", e.name); }
try { gGet.call({}); console.log("no-throw"); } catch (e) { console.log("g-bad:", e.name); }
