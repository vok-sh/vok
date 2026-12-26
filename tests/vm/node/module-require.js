// CommonJS module.require and user-injected require.cache entries.
const path = require("node:path");
const fs = require("node:fs");
const os = require("node:os");

const p = module.require("node:path");
console.log(
    typeof module.require,
    Object.keys(module).includes("require"),
    p.join("a", "b")
);

const dir = fs.realpathSync(fs.mkdtempSync(path.join(os.tmpdir(), "vok-modreq-")));
const fake = path.join(dir, "mock.js");
fs.writeFileSync(fake, "module.exports = { mocked: 1, mod: module };\n");
const sibling = path.join(dir, "sib.js");
fs.writeFileSync(sibling, "module.exports = { sib: 42 };\n");
const unloaded = path.join(dir, "unloaded.js");
fs.writeFileSync(unloaded, "module.exports = { ok: 123 };\n");
const esmBase = path.join(dir, "base.js");
fs.writeFileSync(esmBase, "exports.val = 7;\n");
const esmA = path.join(dir, "a.mjs");
fs.writeFileSync(esmA, 'export * from "./base.js";\n');
const esmB = path.join(dir, "b.mjs");
fs.writeFileSync(esmB, 'export * from "./base.js";\n');
const esmC = path.join(dir, "c.mjs");
fs.writeFileSync(esmC, 'export * from "./a.mjs";\nexport * from "./b.mjs";\n');

// module.require on a required child module resolves relative to that child's directory.
const child = require(fake);
console.log("child.require:", child.mod.require("./sib.js").sib);
console.log("viaCall:", module.require.call(child.mod, "./sib.js").sib);

// Plain receiver without children loading an uncached file must not crash, and getter filename works.
console.log("plainUncached:", module.require.call({ id: fake, filename: fake, path: dir, paths: [] }, "./unloaded.js").ok);
console.log("getterFile:", module.require.call({ id: fake, get filename() { return fake; }, path: dir, paths: [] }, "./sib.js").sib);

// Custom frozen object injected into require.cache (as resolve's tests do).
require.cache[fake] = Object.freeze({ exports: { mocked: 99 } });
console.log("frozen:", require(fake).mocked);

// Getter on require.cache is invoked and its exports returned.
Object.defineProperty(require.cache, fake, {
    get() { return { exports: { viaGetter: 55 } }; },
    configurable: true,
    enumerable: true
});
console.log("cacheGetter:", require(fake).viaGetter);
delete require.cache[fake];

// Non-nullish primitive in require.cache returns undefined exports (matching Node).
require.cache[fake] = 42;
console.log("primCache:", require(fake));

// Null entry in require.cache throws TypeError rather than crashing.
require.cache[fake] = null;
let nullErr = "";
try { require(fake); } catch (e) { nullErr = e.name; }
console.log("nullErr:", nullErr);

// Undefined entry in require.cache acts as cache miss and loads file.
require.cache[fake] = undefined;
console.log("undef:", require(fake).mocked);

// ESM diamond export * and namespace identity over a frozen user-injected require.cache entry.
require.cache[esmBase] = Object.freeze({ exports: { val: 7 } });
(async () => {
    const ns1 = await import("file://" + esmBase);
    const ns2 = await import("file://" + esmBase);
    const diamond = await import("file://" + esmC);
    const leaked = Object.getOwnPropertyNames(require.cache).some((k) => k.includes("externalStates"));
    console.log("esm:", ns1 === ns2, ns1.default.val, diamond.val, leaked);
    delete require.cache[fake];
    delete require.cache[sibling];
    delete require.cache[unloaded];
    delete require.cache[esmBase];
    fs.rmSync(dir, { recursive: true, force: true });
})();
