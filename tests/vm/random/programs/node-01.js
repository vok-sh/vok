// Node path module: join, resolve, normalize, relative, parse, format, posix.
const path = require("node:path");

console.log("join1:", path.posix.join("/foo", "bar", "baz/asdf", "quux", ".."));
console.log("join2:", path.posix.join("a", "", "b", ".", "c"));
console.log("join3:", path.posix.join());

console.log("norm1:", path.posix.normalize("/foo/bar//baz/asdf/quux/.."));
console.log("norm2:", path.posix.normalize("a/b/../../c/./d/"));
console.log("norm3:", path.posix.normalize(""));
console.log("norm4:", path.posix.normalize(".."));

console.log("resolve1:", path.posix.resolve("/foo/bar", "./baz"));
console.log("resolve2:", path.posix.resolve("/foo/bar", "/tmp/file/"));
console.log("resolve3:", path.posix.resolve("/a/b", "../c", "d/e"));

console.log("rel1:", path.posix.relative("/data/orandea/test/aaa", "/data/orandea/impl/bbb"));
console.log("rel2:", path.posix.relative("/a/b/c", "/a/b/c"));
console.log("rel3:", path.posix.relative("/a/b", "/a/b/c/d"));

const samples = [
  "/home/user/dir/file.txt",
  "/home/user/dir/.bashrc",
  "/home/user/dir/archive.tar.gz",
  "relative/path/",
  "/",
  "index.html",
];

for (const s of samples) {
  const p = path.posix.parse(s);
  console.log(
    "parts:", s,
    "| dir:", path.posix.dirname(s),
    "| base:", path.posix.basename(s),
    "| ext:", path.posix.extname(s),
    "| abs:", path.posix.isAbsolute(s)
  );
  console.log("  parsed:", JSON.stringify(p), "fmt:", path.posix.format(p));
}

console.log("base-strip:", path.posix.basename("/foo/bar/baz.html", ".html"));
console.log("base-nostrip:", path.posix.basename("/foo/bar/baz.html", ".js"));

console.log("format1:", path.posix.format({ root: "/ignored", dir: "/home/user/dir", base: "file.txt" }));
console.log("format2:", path.posix.format({ root: "/", base: "file.txt", ext: "ignored" }));
console.log("format3:", path.posix.format({ dir: "/home/user", name: "app", ext: ".js" }));

console.log("sep:", path.posix.sep, "delim:", path.posix.delimiter);

// Windows path parsing and joining via path.win32
console.log("win-join:", path.win32.join("C:\\Users", "alice", "..", "bob", "file.txt"));
console.log("win-norm:", path.win32.normalize("C:\\a\\b\\..\\c\\.\\d\\"));
console.log("win-parse:", JSON.stringify(path.win32.parse("C:\\dir\\sub\\app.exe")));
console.log("win-rel:", path.win32.relative("C:\\a\\b\\c", "C:\\a\\d\\e"));
console.log("win-abs:", path.win32.isAbsolute("C:\\foo"), path.win32.isAbsolute("foo\\bar"));
console.log("win-sep:", path.win32.sep, "win-delim:", path.win32.delimiter);

// Edge cases: trailing dots, root dirname, extname of dotfiles
console.log("dot-ext:", path.posix.extname(".env"), path.posix.extname(".env.local"), path.posix.extname("file."));
console.log("root-dir:", path.posix.dirname("/"), path.posix.basename("/"));
