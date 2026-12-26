// Node crypto module: createHash, createHmac, multi-update, encodings, timingSafeEqual.
const crypto = require("node:crypto");

const inputs = ["", "hello", "The quick brown fox jumps over the lazy dog", "héllo 🚀"];

for (const alg of ["md5", "sha1", "sha256", "sha512"]) {
  for (const text of inputs) {
    const hex = crypto.createHash(alg).update(text, "utf8").digest("hex");
    console.log(alg, JSON.stringify(text), hex);
  }
}

// Multi-part update equals single update
const single = crypto.createHash("sha256").update("part1-part2-part3").digest("hex");
const multi = crypto
  .createHash("sha256")
  .update("part1-")
  .update(Buffer.from("part2-"))
  .update("part3")
  .digest("hex");
console.log("multi-eq:", single === multi);

// Digest encodings: base64 and Buffer
const b64 = crypto.createHash("sha256").update("encoding-test").digest("base64");
const buf = crypto.createHash("sha256").update("encoding-test").digest();
console.log("b64:", b64);
console.log("buf:", Buffer.isBuffer(buf), buf.length, buf.toString("base64") === b64);

// HMAC with string and Buffer keys
const hmac1 = crypto.createHmac("sha256", "secret-key").update("message").digest("hex");
const hmac2 = crypto
  .createHmac("sha256", Buffer.from("secret-key"))
  .update("mes")
  .update("sage")
  .digest("hex");
console.log("hmac256:", hmac1, "eq:", hmac1 === hmac2);

const hmac512 = crypto.createHmac("sha512", "k").update("payload").digest("base64");
console.log("hmac512:", hmac512);

// timingSafeEqual
const a = Buffer.from("abcdef");
const b = Buffer.from("abcdef");
const c = Buffer.from("abcdeg");
console.log("tse:", crypto.timingSafeEqual(a, b), crypto.timingSafeEqual(a, c));
try {
  crypto.timingSafeEqual(a, Buffer.from("short"));
  console.log("tse-len:ok");
} catch (e) {
  console.log("tse-len:", e instanceof RangeError);
}

// sha384 and pbkdf2Sync
const sha384 = crypto.createHash("sha384").update("deterministic-input").digest("hex");
console.log("sha384-len:", sha384.length, sha384.slice(0, 16));

const dk = crypto.pbkdf2Sync("password", "salt", 1000, 32, "sha256");
console.log("pbkdf2:", Buffer.isBuffer(dk), dk.length, dk.toString("hex"));

// Hash copy (if supported) or independent instances
const hA = crypto.createHash("sha256").update("prefix-");
const hB = crypto.createHash("sha256").update("prefix-");
console.log("indep:", hA.update("1").digest("hex") !== hB.update("2").digest("hex"));

// randomBytes returns Buffer of requested length
const rb = crypto.randomBytes(16);
console.log("rand:", Buffer.isBuffer(rb), rb.length);
