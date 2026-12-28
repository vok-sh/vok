const bad = [
  "class C { #x; m() { delete this.#x; } }",
  "class C { #x; m() { delete (this.#x); } }",
  "class C { #x; m() { delete this?.#x; } }",
  "class C { #constructor = 1; }",
  "class C { #constructor() {} }",
  "class C { constructor = 1; }",
  "class C { static constructor = 1; }",
  "class C { static prototype = 1; }",
  "class C { static prototype() {} }",
  "class C { async constructor() {} }",
  "class C { *constructor() {} }",
  "class C { get constructor() {} }",
  "class C { constructor() {} constructor() {} }",
  "class C { #x = 1; #x = 2; }",
  "class C { static get #x() {} set #x(v) {} }"
];
for (const s of bad) {
  try { eval(s); console.log("NO_ERR"); } catch (e) { console.log(e.name); }
}
class Ok {
  #v = 1;
  get #x() { return this.#v; }
  set #x(n) { this.#v = n; }
  static constructor() { return 7; }
  m() { const o = { y: 1 }; return delete (this.#x).y; }
}
console.log(Ok.constructor(), new Ok().m());
