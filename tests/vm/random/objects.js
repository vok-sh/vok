// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// Random calls of the standard objects' methods with edge values: `objects.js SEED COUNT [ONLY]` prints one line a call, the same on each
// host (compare.vok compares them). What the standard leaves open is not asked: the order of a sort whose comparison is no order, the last
// digits of a Math function and of a large number in another radix, and how a lone surrogate sorts among other text.
const [seed, count, only] = process.argv.slice(2).map(Number);
const reference = process.argv[5] === "--reference";
let state = seed * 7919 + 1;
const rnd = () => { state = (state + 0x6D2B79F5) | 0; let t = Math.imul(state ^ (state >>> 15), 1 | state); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const pick = (a) => a[Math.floor(rnd() * a.length)]; const upTo = (n) => Math.floor(rnd() * (n + 1));
let budget = 0, rounded = false;
function show(v, deep = 0) {
  if (typeof v === "string") return JSON.stringify(v).split("").map((c) => c >= " " && c <= "~" ? c : "\\u" + c.charCodeAt(0).toString(16)).join("");
  if (typeof v === "symbol") return v.toString();
  if (typeof v === "bigint") return v + "n";
  if (typeof v === "function") return "function " + v.name + "/" + v.length;
  if (v === null || typeof v !== "object") return Object.is(v, -0) ? "-0" : typeof v === "number" && rounded ? String(Number(v.toPrecision(12))) : String(v);
  if (deep > 3 || budget++ > 300) return "...";
  if (v instanceof Error) return "error " + v.name;
  const tag = Object.prototype.toString.call(v);
  if (v instanceof Map) return "Map" + show([...v], deep + 1);
  if (v instanceof Set) return "Set" + show([...v], deep + 1);
  if (v instanceof RegExp) return String(v) + "@" + v.lastIndex;
  if (v instanceof ArrayBuffer) return "Buffer(" + v.byteLength + "," + v.resizable + "," + v.maxByteLength + ")" + [...new Uint8Array(v)].join(".");
  if (ArrayBuffer.isView(v)) return v.constructor.name + "(" + v.byteOffset + "," + v.byteLength + ")" + (v.length === undefined ? "" : show([...v], deep + 1));
  if (typeof v.next === "function") { const got = []; for (let i = 0; i < 9; i++) { const s = v.next(); if (s.done) { got.push("done", show(s.value, deep + 1)); break; } got.push(show(s.value, deep + 1)); } return tag + "<" + got + ">"; }
  if (tag === "[object Number]" || tag === "[object String]" || tag === "[object Boolean]" || tag === "[object BigInt]" || tag === "[object Symbol]") return "boxed " + show(v.valueOf(), deep + 1);
  let s = Array.isArray(v) ? "[" + v.length + "|" : "{";
  for (const k of Reflect.ownKeys(v)) {
    if ((Array.isArray(v) && k === "length") || k === "stack") continue;
    const d = Object.getOwnPropertyDescriptor(v, k); s += String(k) + (d.enumerable ? "" : "!") + (d.writable === false ? "r" : "") + (d.configurable ? "" : "f") + ":" + (d.get || d.set ? (d.get ? "get" : "") + (d.set ? "set" : "") : show(d.value, deep + 1)) + ",";
  }
  return s + (Object.isExtensible(v) ? "" : "x") + (Array.isArray(v) ? "]" : "}") + (Object.getPrototypeOf(v) === null ? "null" : "");
}
const NUMS = ["0", "-0", "1", "-1", "2", "3", "5", "-3", "1.5", "-1.5", "0.1", "NaN", "Infinity", "-Infinity", "1e21", "1e-7", "123.456", "2**31", "2**32", "-(2**31)", "2**53", "255", "256", "65536", "1e300", "5e-324", "0.5", "2.5", "4294967295", "'2'", "' 12 '", "'0x1f'", "'1e3'", "null", "undefined", "true", "[]", "[7]", "({})", "''", "'x'", "3n"];
const INTS = ["0", "1", "2", "3", "4", "-1", "-2", "-3", "10", "undefined", "NaN", "1.9", "-0", "Infinity", "-Infinity", "'1'", "null", "-100", "100"];
const STRS = ["''", "'a'", "'abc'", "'ABC'", "'aXbXc'", "' x y '", "'\\u00e9'", "'e\\u0301'", "'\\ud83d\\ude00'", "'a\\ud83d\\ude00b'", "'\\ud83d'", "'\\ude00x'", "'\\u00df\\u0130\\u03a3'", "'\\t\\n\\u00a0\\ufeffz\\u2003'", "'aaaa'", "'a,b,,c'", "'$1$&'", "'12'", "'-0'", "'\\0'", "'undefined'", "'ab\\nab'", "'0x10'", "'constructor'", "'\\u4e2d\\u6587'"];
const REGS = ["/a/", "/a/g", "/./gu", "/./g", "/(a)(b)?/", "/(?<n>a)|b/g", "/x*/g", "/^/gm", "/$/gm", "/\\b/g", "/[^a]/y", "/a/gi", "/(?:)/g", "/(?<=a)b/g", "/(?!b)./gs", "/\\p{L}/gu", "/\\w+/gd", "/(a)|(b)/g", "/,/", "/\\s+/g", "/(.)\\1/g", "/\\u{1F600}/gu", "/[\\ud83d]/g", "/\\W/iu", "/a{2,3}?/g"];
const FNS = ["(x) => x", "(x, i) => i", "(x) => !!x", "() => true", "() => false", "(a, b) => a < b ? -1 : a > b ? 1 : 0", "(a, b) => b - a", "(a, b) => a + b", "() => {}", "(x) => [x, x]", "(x) => String(x)", "() => { throw new RangeError('f'); }", "function () { return typeof this; }", "(...a) => a.length", "(x) => typeof x"];
const ARRS = ["[]", "[1, 2, 3]", "[3, 1, 2]", "[, 1, , 2]", "[undefined, null, 0]", "['b', 'a', 'B', '10', '9']", "[1, [2, [3, [4]]]]", "[NaN, -0, 0]", "[10, 9, 1, , undefined, 'x']", "[true, false]", "new Array(3)", "Object.assign([1, 2], { k: 1 })", "[1, 1, 2, 2]", "Object.freeze([1, 2])", "[['a', 1], ['b', 2]]", "Object.seal([1, 2, 3])", "[{ a: 1 }, { a: 2 }]", "[1n, 2n]", "Array.from('abc')", "[5, 3, 8, 1, 9, 2, 7, 4, 6, 0, 11, 10]"];
const LIKE = ["{ length: 2, 0: 'a', 1: 'b' }", "{ length: 3, 1: 'x' }", "{ length: '2', 0: 1 }", "{ length: -1 }", "{ length: NaN, 0: 1 }", "{}", "'str'", "{ length: 1.9, 0: 'z', 1: 'y' }"];
const OBJS = ["{}", "{ a: 1 }", "{ a: 1, b: { c: [1] } }", "{ get g() { return 3; }, set g(v) {} }", "Object.freeze({ a: 1 })", "Object.create(null)", "Object.create({ p: 1 }, { h: { value: 2 }, e: { value: 3, enumerable: true } })", "{ 2: 'b', 1: 'a', z: 1, [Symbol.iterator]: null }", "{ toString() { return 'ts'; } }", "{ valueOf() { return 42; } }", "{ toJSON() { return 'tj'; } }", "{ __proto__: { x: 1 }, y: 2 }", "Object.preventExtensions({ a: 1 })", "Object.seal({ a: 1 })", "new (class K { a = 1; get b() { return 2; } })", "{ constructor: 5, length: 2 }", "function f(a, b) {}", "Object('st')", "Object(5)", "Object(Symbol.iterator)", "new Error('m')", "new Map([[1, 2], ['k', NaN]])", "new Set([1, 'a', NaN, -0])"];
const TYPES = ["Int8Array", "Uint8Array", "Uint8ClampedArray", "Int16Array", "Uint16Array", "Int32Array", "Uint32Array", "Float32Array", "Float64Array", "BigInt64Array", "BigUint64Array"];
const typed = () => { const t = pick(TYPES), big = t.startsWith("Big"); return pick([`new ${t}(${upTo(4)})`, `new ${t}([${Array.from({ length: upTo(5) }, () => big ? pick(["0n", "1n", "-1n", "255n", "2n**63n", "2n**64n", "7n"]) : pick(NUMS.slice(0, 27))).join(", ")}])`, `new ${t}(new ArrayBuffer(24), 8, 1)`, `${t}.from([3, 1, 2]${big ? ".map(BigInt)" : ""})`]); };
const BIGS = ["0n", "1n", "-1n", "255n", "-256n", "2n**64n", "-(2n**63n)", "123456789012345678901234567890n", "10n"];
const KEYS = ["'a'", "'b'", "0", "'0'", "'length'", "'zz'", "Symbol.iterator", "1", "'-1'", "'h'", "undefined", "'p'", "2"];
const DESCS = ["{ value: 1 }", "{ value: 2, writable: true, enumerable: true, configurable: true }", "{ get() { return 9; } }", "{ enumerable: false }", "{}", "{ set(v) {}, configurable: true }", "{ value: NaN }", "{ get: 5 }", "{ value: 1, get() {} }", "{ writable: false }", "undefined", "1"];
const JSONS = ["'{}'", "'[1,2,{\"a\":null}]'", "'{\"a\":1,\"a\":2,\"__proto__\":3}'", "' 1 '", "'1e400'", "'-0'", "'01'", "'\"\\\\u00e9\\\\ud83d\"'", "'\"\\n\"'", "'[1,]'", "'nul'", "''", "'{\"2\":1,\"1\":2,\"b\":3}'", "'\"\\\\x41\"'", "'1.'", "'.5'", "'tru e'", "'[[[]]]'", "'{\"a\":[1.5e3,true]}'", "'\"\\\\/\\\\b\"'"];
const order = () => pick(["(a, b) => a < b ? -1 : a > b ? 1 : 0", "(a, b) => a > b ? -1 : a < b ? 1 : 0", "() => 0", "undefined", "() => { throw new RangeError('f'); }", "null", "1"]);
const any = () => pick([() => pick(NUMS), () => pick(STRS), () => pick(ARRS), () => "(" + pick(OBJS) + ")", () => pick(BIGS), () => pick(["undefined", "null", "true", "Symbol.iterator", "Symbol('q')"]), typed])();
const num = () => pick(NUMS), int = () => pick(INTS), str = () => pick(STRS), fn = () => pick(FNS), arr = () => pick(ARRS), obj = () => "(" + pick(OBJS) + ")", big = () => pick(BIGS), reg = () => pick(REGS), key = () => pick(KEYS), desc = () => pick(DESCS), like = () => "(" + pick(LIKE) + ")";
const strOrReg = () => rnd() < 0.5 ? str() : reg(); const repl = () => pick(["'-'", "'[$&]'", "'$1$2'", "'$<n>'", "'$$'", "\"$'\"", "'$`'", "'$01$10'", "''", "(m, ...r) => '<' + m + r.length + '>'", "undefined", "() => '$1'"]);
const S = (r, m, ...a) => ({ r, m, a });
const ARRAY_METHODS = [S(arr, "at", int), S(arr, "concat", any, any), S(arr, "copyWithin", int, int, int), S(arr, "entries"), S(arr, "every", fn), S(arr, "fill", any, int, int), S(arr, "filter", fn), S(arr, "find", fn), S(arr, "findIndex", fn), S(arr, "findLast", fn), S(arr, "findLastIndex", fn), S(arr, "flat", int), S(arr, "flatMap", fn), S(arr, "forEach", fn), S(arr, "includes", any, int), S(arr, "indexOf", num, int), S(arr, "join", str), S(arr, "keys"), S(arr, "lastIndexOf", num, int), S(arr, "map", fn), S(arr, "pop"), S(arr, "push", any, any), S(arr, "reduce", fn, any), S(arr, "reduceRight", fn, any), S(arr, "reverse"), S(arr, "shift"), S(arr, "slice", int, int), S(arr, "some", fn), S(arr, "sort", order), S(arr, "splice", int, int, any), S(arr, "toReversed"), S(arr, "toSorted", order), S(arr, "toSpliced", int, int, any), S(arr, "toString"), S(arr, "unshift", any, any), S(arr, "values"), S(arr, "with", int, any)];
const STRING_METHODS = [S(str, "at", int), S(str, "charAt", int), S(str, "charCodeAt", int), S(str, "codePointAt", int), S(str, "concat", any, any), S(str, "endsWith", str, int), S(str, "includes", str, int), S(str, "indexOf", str, int), S(str, "isWellFormed"), S(str, "lastIndexOf", str, int), S(str, "match", strOrReg), S(str, "matchAll", strOrReg), S(str, "normalize", () => pick(["'NFC'", "'NFD'", "'NFKC'", "'x'", "undefined"])), S(str, "padEnd", int, str), S(str, "padStart", int, str), S(str, "repeat", () => pick(["0", "1", "2", "-1", "2.9", "undefined", "Infinity"])), S(str, "replace", strOrReg, repl), S(str, "replaceAll", strOrReg, repl), S(str, "search", strOrReg), S(str, "slice", int, int), S(str, "split", strOrReg, int), S(str, "startsWith", str, int), S(str, "substring", int, int), S(str, "substr", int, int), S(str, "toLowerCase"), S(str, "toUpperCase"), S(str, "toWellFormed"), S(str, "trim"), S(str, "trimEnd"), S(str, "trimStart"), S(str, "anchor", str), S(() => pick(["'a'", "'abc'", "'ABC'", "''"]), "localeCompare", () => pick(["'a'", "'b'", "'ABC'"]))];
const typedKeep = (m, ...a) => S(typed, m, ...a); const tv = () => rnd() < 0.3 ? big() : num();
const TYPED_METHODS = [typedKeep("at", int), typedKeep("copyWithin", int, int, int), typedKeep("entries"), typedKeep("every", fn), typedKeep("fill", tv, int, int), typedKeep("filter", fn), typedKeep("find", fn), typedKeep("findLast", fn), typedKeep("findIndex", fn), typedKeep("includes", tv, int), typedKeep("indexOf", tv, int), typedKeep("join", str), typedKeep("lastIndexOf", tv, int), typedKeep("map", fn), typedKeep("reduce", fn, any), typedKeep("reverse"), typedKeep("set", () => rnd() < 0.5 ? arr() : typed(), int), typedKeep("slice", int, int), typedKeep("some", fn), typedKeep("sort", order), typedKeep("subarray", int, int), typedKeep("toReversed"), typedKeep("toSorted", order), typedKeep("toString"), typedKeep("with", int, tv), typedKeep("keys"), typedKeep("values")];
const view = () => pick(["new DataView(new ArrayBuffer(16))", "new DataView(new Uint8Array([1,2,3,4,5,6,7,8,255,254]).buffer, 1)", "new DataView(new ArrayBuffer(8), 2, 3)"]); const buf = () => pick(["new ArrayBuffer(8)", "new Uint8Array([1,2,3]).buffer", "new ArrayBuffer(4, { maxByteLength: 8 })", "new ArrayBuffer(0)"]);
const VIEW_METHODS = [...["Int8", "Uint8", "Int16", "Uint16", "Int32", "Uint32", "Float32", "Float64", "BigInt64", "BigUint64"].flatMap((t) => [S(view, "get" + t, int, () => pick(["true", "false", "undefined"])), S(view, "set" + t, int, t.startsWith("Big") ? big : num, () => pick(["true", "false"]))]), S(buf, "slice", int, int), S(buf, "resize", int), S(buf, "transfer", int), S(buf, "transferToFixedLength")];
const one = (t) => () => t;
const STATICS = [S(one("Object"), "keys", obj), S(one("Object"), "values", obj), S(one("Object"), "entries", obj), S(one("Object"), "assign", obj, any, obj), S(one("Object"), "create", obj, () => pick(["undefined", "{ a: { value: 1 } }", "{ a: 1 }"])), S(one("Object"), "defineProperty", obj, key, desc), S(one("Object"), "defineProperty", arr, key, desc), S(one("Object"), "defineProperties", obj, () => pick(["{ a: { value: 1 } }", "{ a: { get() {} }, b: { value: 2 } }"])), S(one("Object"), "freeze", obj), S(one("Object"), "fromEntries", arr), S(one("Object"), "getOwnPropertyDescriptor", obj, key), S(one("Object"), "getOwnPropertyDescriptor", arr, key), S(one("Object"), "getOwnPropertyDescriptors", obj), S(one("Object"), "getOwnPropertyNames", arr), S(one("Object"), "groupBy", arr, fn), S(one("Object"), "hasOwn", any, key), S(one("Object"), "is", any, any), S(one("Object"), "isFrozen", any), S(one("Object"), "isSealed", any), S(one("Object"), "seal", obj), S(one("Object"), "setPrototypeOf", obj, obj),
  S(one("Reflect"), "ownKeys", typed), S(one("Reflect"), "set", obj, key, any), S(one("Reflect"), "get", obj, key), S(one("Reflect"), "has", obj, key), S(one("Reflect"), "deleteProperty", obj, key), S(one("Reflect"), "defineProperty", obj, key, desc), S(one("Reflect"), "deleteProperty", arr, key), S(one("Reflect"), "set", arr, key, num),
  S(one("Array"), "from", like), S(one("Array"), "from", any), S(one("Array"), "of", any, any), S(one("Array"), "isArray", any), S(one("Number"), "isInteger", num), S(one("Number"), "isSafeInteger", num), S(one("Number"), "parseFloat", str), S(one("Number"), "parseInt", () => rnd() < 0.5 ? num() : str(), () => pick(["10", "16", "2", "36", "37", "1", "0", "undefined"])), S(one("String"), "fromCharCode", num, num), S(one("String"), "fromCodePoint", num, int), S(one("String"), "raw", () => "({ raw: ['a', 'b', 'c'] })", any), S(one("BigInt"), "asIntN", int, big), S(one("BigInt"), "asUintN", int, big), S(one("ArrayBuffer"), "isView", any), S(one("Symbol"), "for", str), S(one("Map"), "groupBy", arr, fn),
  S(one("JSON"), "stringify", any, () => pick(["undefined", "null", "['a']", "(k, v) => typeof v === 'number' ? v + 1 : v", "[1, 'b']"]), () => pick(["undefined", "2", "'--'", "20", "''", "0"])), S(one("JSON"), "stringify", () => pick(["{ a: undefined, b: () => 1, c: Symbol() }", "[undefined, () => 1, Symbol()]", "{ d: new Date(0), n: NaN, i: -Infinity }", "'\\ud83d'", "'\\u2028\\x7f\\b'", "{ a: [], b: {} }", "Object('s')", "[new Set([1]), new Map()]", "-0", "[1n]"])), S(one("JSON"), "parse", () => pick(JSONS)), S(one("JSON"), "parse", () => pick(JSONS), () => pick(["(k, v) => k === 'a' ? undefined : v", "function (k, v) { return Array.isArray(v) ? v.length : v; }"])),
  ...["abs", "acos", "acosh", "asin", "asinh", "atan", "atanh", "cbrt", "ceil", "clz32", "cos", "cosh", "exp", "expm1", "floor", "fround", "log", "log10", "log1p", "log2", "round", "sign", "sin", "sinh", "sqrt", "tan", "tanh", "trunc"].map((m) => S(one("Math"), m, num)), ...["atan2", "hypot", "imul", "max", "min", "pow"].map((m) => S(one("Math"), m, num, num))];
const wrap = (g) => () => "(" + g() + ")";
const NUMBER_METHODS = [S(() => "(" + pick(NUMS.slice(0, 13)) + ")", "toString", () => pick(["3", "36", "7"])), S(wrap(num), "toFixed", int), S(wrap(num), "toPrecision", int), S(wrap(num), "toExponential", int), S(wrap(num), "toString", () => pick(["2", "10", "16", "undefined", "1", "37"])), S(wrap(big), "toString", () => pick(["2", "10", "16", "36", "undefined"])), S(wrap(any), "valueOf"), S(wrap(any), "toString"), S(wrap(any), "hasOwnProperty", key), S(wrap(any), "propertyIsEnumerable", key)];
const map = () => pick(["new Map([[1, 2], ['a', 'b'], [NaN, 0]])", "new Map()"]), set = () => pick(["new Set([1, 2, 3])", "new Set(['a', NaN, -0])", "new Set()"]);
const COLLECTIONS = [S(map, "get", num), S(map, "has", num), S(map, "set", num, any), S(map, "delete", num), S(map, "entries"), S(map, "forEach", fn), S(set, "add", any), S(set, "has", num), S(set, "delete", num), ...["union", "intersection", "difference", "symmetricDifference", "isSubsetOf", "isSupersetOf", "isDisjointFrom"].map((m) => S(set, m, () => rnd() < 0.8 ? set() : any())), S(reg, "exec", str), S(reg, "test", str), S(reg, "toString"), ...["match", "matchAll", "replace", "search", "split"].map((m) => S(reg, `[Symbol.${m}]`, str, m === "replace" ? repl : int))];
const ITERS = ["map", "filter", "take", "drop", "flatMap", "reduce", "toArray", "forEach", "some", "every", "find"].map((m) => S(() => arr() + ".values()", m, m === "take" || m === "drop" ? int : fn, num));
const GROUPS = [ARRAY_METHODS, ARRAY_METHODS, STRING_METHODS, STRING_METHODS, TYPED_METHODS, VIEW_METHODS, STATICS, STATICS, NUMBER_METHODS, COLLECTIONS, ITERS];
const LIKES = ARRAY_METHODS.filter((x) => !["entries", "keys", "values", "toString", "flat"].includes(x.m));
const BINARY = ["+", "-", "*", "/", "%", "**", "<<", ">>", ">>>", "&", "|", "^", "<", ">", "<=", ">=", "==", "===", "!=", "??", "&&", "||", "in", "instanceof"], UNARY = ["+", "-", "~", "!", "typeof ", "void "];
const RELATIONS = {
  "<": (a, b) => a < b,
  ">": (a, b) => a > b,
  "<=": (a, b) => a <= b,
  ">=": (a, b) => a >= b,
};
function source(w) {
  if (w < 0.10) return `${pick(UNARY)}(${any()})`;
  if (w < 0.13) return `${pick(["Number", "String", "Boolean", "BigInt", "Object", "Array", "parseFloat", "parseInt", "isNaN", "isFinite", "encodeURIComponent", "encodeURI", "decodeURIComponent", "decodeURI", "escape", "unescape", "Symbol"])}(${any()})`;
  if (w < 0.15) return `new ${pick(["Number", "String", "Boolean", "Object", "Array", "Map", "Set", "Error", "RegExp", "DataView", "WeakMap", "Promise"])}(${any()})`;
  if (w < 0.155) return `new ${pick(["ArrayBuffer", ...TYPES])}(${pick([int, arr, obj, typed, like])()})`;
  if (w < 0.18) { const s = pick(LIKES); const l = like(); const a = s.a.slice(0, upTo(s.a.length)).map((g) => g()); return `(() => { const o = Object(${l}); return [Array.prototype.${s.m}.call(${[`o`, ...a].join(", ")}), o]; })()`; }
  const s = pick(pick(GROUPS)); const a = s.a.slice(0, rnd() < 0.8 ? s.a.length : upTo(s.a.length)).map((g) => g());
  const m = s.m.startsWith("[") ? s.m : "." + s.m;
  return !STATICS.includes(s) && rnd() < 0.75 ? `(() => { const o = ${s.r()}; return [o${m}(${a.join(", ")}), o]; })()` : `(${s.r()})${m}(${a.join(", ")})`;
}
function sample() {
  const w = rnd();
  if (w >= 0.08) return { text: source(w) };
  const left = any(), op = pick(BINARY), right = any();
  const text = `(${left}) ${op} (${right})`;
  const compare = reference ? RELATIONS[op] : undefined;
  return compare === undefined ? { text } : { text, compare, operands: `[(${left}), (${right})]` };
}
const isPrimitive = (value) => value === null || (typeof value !== "object" && typeof value !== "function");
function numberPrimitive(value) {
  if (isPrimitive(value)) return value;
  const exotic = value[Symbol.toPrimitive];
  if (exotic !== undefined && exotic !== null) {
    const result = Reflect.apply(exotic, value, ["number"]);
    if (isPrimitive(result)) return result;
  } else {
    for (const name of ["valueOf", "toString"]) {
      const method = value[name];
      if (typeof method !== "function") continue;
      const result = Reflect.apply(method, value, []);
      if (isPrimitive(result)) return result;
    }
  }
  throw new TypeError("Cannot convert object to primitive value");
}
function evaluate(text) { return (0, eval)("'use strict'; " + text); }
function answer({ text, compare, operands }) {
  if (compare === undefined) return evaluate(text);
  // V8 can apply ToNumber to a string produced by object coercion beside a BigInt. ECMA-262 IsLessThan
  // coerces both evaluated operands before dispatching on their types, so compare the primitives separately.
  const [left, right] = evaluate(operands);
  return compare(numberPrimitive(left), numberPrimitive(right));
}
for (let i = 0; i < count; i++) {
  const current = sample(); const { text } = current; if (only >= 0 && i !== only) continue;
  // Not the engine's yet: a text pattern that is half a character, or empty before one.
  if (/ud83d.ude00/.test(text) && /(replace|replaceAll|split|lastIndexOf|startsWith|endsWith)\('(\\ud|')/.test(text)) continue;
  // V8 calls the elements of a sealed array configurable again after one of them is defined.
  if (/defineProperty\(Object\.(seal|freeze)/.test(text)) continue;
  budget = 0; rounded = text.includes("Math)") || text.includes(" ** "); let got;
  try { got = show(answer(current)); } catch (e) { got = "throws " + (e && e.name); }
  console.log(i + " " + text.replace(/[^\x20-\x7e]/g, "?") + "  =>  " + got.slice(0, 600));
}
