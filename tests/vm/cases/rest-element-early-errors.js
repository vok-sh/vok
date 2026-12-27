const bad = [
  "function f(...a = 1) {}",
  "function f(...a, b) {}",
  "function f(...a,) {}",
  "const g = (...a = 1) => {};",
  "const g = (...a, b) => {};",
  "const g = (...a,) => {};",
  "const [...a, b] = [1, 2];",
  "const [...a,] = [1, 2];",
  "const {...a, b} = { x: 1 };",
  "const {...a,} = { x: 1 };",
  "const {...{a}} = { a: 1 };",
  "let a, b; [...a, b] = [1, 2];",
  "let a, b; ({...a, b} = { x: 1 });",
  "let a; ({...{a}} = { a: 1 });"
];
for (const s of bad) {
  try { eval(s); console.log("NO_ERR"); } catch (e) { console.log(e.name); }
}
const [x, ...xs] = [1, 2, 3];
const { a, ...rest } = { a: 1, b: 2, c: 3 };
console.log(x, xs.join(","), a, Object.keys(rest).join(","));
