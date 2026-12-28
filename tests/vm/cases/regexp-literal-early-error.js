const bad = [
  "if (false) /(?m-m:a)/;",
  "if (false) /\\P{ASCII=N}/u;",
  "if (false) /a/uv;",
  "if (false) /a/gg;",
  "if (false) /(?<a>x)(?<a>y)/;",
  "if (false) /[a--b]/v;",
  "function f() { /[/; }"
];
for (const src of bad) {
  try {
    eval(src);
    console.log("NO_ERR");
  } catch (e) {
    console.log(e.name);
  }
}
console.log(/(?<a>\d+)/.exec("42").groups.a);
