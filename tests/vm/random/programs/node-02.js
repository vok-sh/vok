// Node url module and WHATWG URL / URLSearchParams.
const url = require("node:url");

const u = new URL("https://user:pass@example.com:8443/a/b/c?x=1&y=hello%20world&x=2#frag");
console.log("href:", u.href);
console.log("origin:", u.origin);
console.log("proto:", u.protocol, "user:", u.username, "pass:", u.password);
console.log("host:", u.host, "hostname:", u.hostname, "port:", u.port);
console.log("path:", u.pathname, "search:", u.search, "hash:", u.hash);

// Mutating URL components
u.port = "443"; // default port for https should be elided
u.pathname = "/api/v2/items";
u.searchParams.append("tag", "a&b");
u.searchParams.delete("x");
u.searchParams.set("y", "updated");
u.hash = "top";
console.log("mutated:", u.href);

// Relative URL resolution
const base = "https://example.com/docs/v1/guide.html";
for (const rel of ["intro.html", "../v2/api.html", "/root", "?q=1", "#sec", "//cdn.example.net/x.js"]) {
  console.log("rel:", rel, "->", new URL(rel, base).href);
}

// URLSearchParams operations
const sp = new URLSearchParams("b=2&a=1&b=3&c=hello+world");
console.log("get:", sp.get("b"), "all:", sp.getAll("b").join(","), "has:", sp.has("a"), sp.has("z"));
sp.sort();
console.log("sorted:", sp.toString());
const pairs = [];
for (const [k, v] of sp) pairs.push(k + "=" + v);
console.log("iter:", pairs.join(" | "));

// Construct from object and array of tuples
console.log("fromObj:", new URLSearchParams({ k1: "v1", k2: "a b" }).toString());
console.log("fromArr:", new URLSearchParams([["x", "1"], ["x", "2"]]).toString());

// fileURLToPath & pathToFileURL
const fu = url.pathToFileURL("/tmp/hello world/file#1.txt");
console.log("fileUrl:", fu.href);
console.log("backPath:", url.fileURLToPath(fu));

// Invalid URL throws TypeError
try {
  new URL("not a url");
  console.log("bad:ok");
} catch (e) {
  console.log("bad:", e instanceof TypeError);
}

// URL.canParse and URL.parse helpers
if (typeof URL.canParse === "function") {
  console.log("canParse:", URL.canParse("https://example.com"), URL.canParse("/rel", "https://a.test"), URL.canParse("://bad"));
}
const cloneUrl = new URL(u);
cloneUrl.searchParams.delete("y");
cloneUrl.hash = "";
console.log("cloneUrl:", cloneUrl.href, "keys:", [...cloneUrl.searchParams.keys()].join(","));
console.log("sp-size:", cloneUrl.searchParams.size, "toJSON:", cloneUrl.toJSON());
