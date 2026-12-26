// Node fs module operations inside a temporary folder (cleaned up, path not printed).
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");

const dir = fs.mkdtempSync(path.join(os.tmpdir(), "vok-fs-test-"));

try {
  // Write, read, append text file
  const f1 = path.join(dir, "hello.txt");
  fs.writeFileSync(f1, "line1\n", "utf8");
  fs.appendFileSync(f1, "line2\n", "utf8");
  console.log("read1:", JSON.stringify(fs.readFileSync(f1, "utf8")));
  console.log("exists1:", fs.existsSync(f1));

  // Binary Buffer write & read
  const fbin = path.join(dir, "data.bin");
  const raw = Buffer.from([0, 1, 2, 127, 128, 255]);
  fs.writeFileSync(fbin, raw);
  const got = fs.readFileSync(fbin);
  console.log("bin:", Buffer.isBuffer(got), got.length, Array.from(got).join(","));

  // Nested directories, copy, rename, readdir, stat
  const sub = path.join(dir, "a", "b", "c");
  fs.mkdirSync(sub, { recursive: true });
  const f2 = path.join(sub, "copy.txt");
  fs.copyFileSync(f1, f2);
  const f3 = path.join(sub, "renamed.txt");
  fs.renameSync(f2, f3);

  const stFile = fs.statSync(f3);
  const stDir = fs.statSync(sub);
  console.log("stat-file:", stFile.isFile(), stFile.isDirectory(), stFile.size);
  console.log("stat-dir:", stDir.isFile(), stDir.isDirectory());

  const rootEntries = fs.readdirSync(dir).sort();
  console.log("rootEntries:", rootEntries.join(","));
  const subEntries = fs.readdirSync(sub).sort();
  console.log("subEntries:", subEntries.join(","));

  // Unlink & error code check (ENOENT)
  fs.unlinkSync(f1);
  console.log("existsAfterUnlink:", fs.existsSync(f1));
  try {
    fs.readFileSync(f1);
    console.log("missing:ok");
  } catch (e) {
    console.log("missing-code:", e.code);
  }

  // Exclusive create (wx) and EEXIST check
  const fExcl = path.join(dir, "once.txt");
  fs.writeFileSync(fExcl, "first", { flag: "wx" });
  try {
    fs.writeFileSync(fExcl, "second", { flag: "wx" });
    console.log("excl:ok");
  } catch (e) {
    console.log("excl-code:", e.code);
  }

  // readdirSync withFileTypes
  const dirents = fs.readdirSync(dir, { withFileTypes: true }).sort((a, b) => a.name.localeCompare(b.name));
  console.log("dirents:", dirents.map((d) => `${d.name}:${d.isDirectory() ? "D" : "F"}`).join(","));
} finally {
  fs.rmSync(dir, { recursive: true, force: true });
}
console.log("cleaned:", !fs.existsSync(dir));
