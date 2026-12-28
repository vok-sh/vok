const bytes = new Uint8Array([0x00, 0x01, 0x0f, 0x7f, 0x80, 0xfe, 0xff]);
console.log("toHex:", bytes.toHex());
console.log("fromHex:", Array.from(Uint8Array.fromHex("00010f7f80feff")).join(","));
console.log("toBase64:", bytes.toBase64(), bytes.toBase64({ alphabet: "base64url", omitPadding: true }));
console.log("fromBase64:", Array.from(Uint8Array.fromBase64("AAEPf4D+/w==")).join(","));
console.log("fromBase64url:", Array.from(Uint8Array.fromBase64("AAEPf4D-_w", { alphabet: "base64url" })).join(","));

const dst = new Uint8Array(4);
const r1 = dst.setFromHex("deadbeefcafe");
console.log("setFromHex:", r1.read, r1.written, dst.toHex());

const dst2 = new Uint8Array(3);
const r2 = dst2.setFromBase64("Zm9vYmFy!!!");
console.log("setFromBase64:", r2.read, r2.written, dst2.toHex());

const dst3 = new Uint8Array(4);
const r3 = dst3.setFromBase64("Zm9vYg", { lastChunkHandling: "stop-before-partial" });
console.log("stop-before-partial:", r3.read, r3.written, dst3.slice(0, r3.written).toHex());

try { Uint8Array.fromBase64("Zm9vYg", { lastChunkHandling: "strict" }); console.log("no-throw"); }
catch (e) { console.log("strict-err:", e.name); }
try { Uint8Array.fromHex("abc"); console.log("no-throw"); }
catch (e) { console.log("odd-hex:", e.name); }

const dstHexErr = new Uint8Array(4);
try { dstHexErr.setFromHex("4142zz"); console.log("hex-prefix: no-throw"); }
catch (e) { console.log("hex-prefix:", e.name, dstHexErr.toHex()); }

const dstHexUtf16 = new Uint8Array(1);
try { dstHexUtf16.setFromHex("41é"); console.log("hex-utf16-odd: no-throw"); }
catch (e) { console.log("hex-utf16-odd:", e.name, dstHexUtf16.toHex()); }

const dstB64Err = new Uint8Array(6);
try { dstB64Err.setFromBase64("Zm9v!!!"); console.log("b64-prefix: no-throw"); }
catch (e) { console.log("b64-prefix:", e.name, dstB64Err.toHex()); }

console.log("lengths:", Uint8Array.fromBase64.length, Uint8Array.fromHex.length, Uint8Array.prototype.toBase64.length, Uint8Array.prototype.toHex.length, Uint8Array.prototype.setFromBase64.length, Uint8Array.prototype.setFromHex.length);
