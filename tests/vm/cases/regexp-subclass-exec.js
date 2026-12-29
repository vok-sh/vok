class CountingRegExp extends RegExp {
  #calls = 0;
  exec(input) {
    this.#calls++;
    return super.exec(input);
  }
  get calls() { return this.#calls; }
}

const re = new CountingRegExp("\\d+", "g");
const replaced = "a1b22c333".replace(re, (s) => `[${s}]`);
console.log(replaced, re.calls);

const re2 = new CountingRegExp("[a-z]+", "g");
const matched = "a1b22c333".match(re2);
console.log(matched.join(","), re2.calls);

const re3 = /(a)(b)/;
re3.exec = () => { const r = ["ab", "X", "Y"]; r.index = 0; return r; };
console.log("ab".replace(re3, "$1-$2"));

const re4 = new CountingRegExp("", "gu");
console.log("😀".match(re4).length);

const re5 = new CountingRegExp("(?<k>a)", "g");
console.log("ab".replace(re5, "[$<k>]"));

const re6 = /a/;
re6.exec = () => { const r = ["a"]; r.index = -5; return r; };
const re7 = /a/;
re7.exec = () => { const r = ["a"]; r.index = 99; return r; };
console.log("ab".replace(re6, "Z"), "ab".replace(re7, "Z"));
