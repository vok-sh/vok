class CountingRegExp extends RegExp {
  #hits = 0;
  exec(str) {
    const res = super.exec(str);
    if (res) this.#hits++;
    return res;
  }
  get hits() {
    return this.#hits;
  }
}

const r = new CountingRegExp("\\d+", "g");
console.log(r instanceof CountingRegExp, r instanceof RegExp);
const out = [];
let m;
while ((m = r.exec("a12b34c5")) !== null) {
  out.push(m[0]);
}
console.log(out.join(","));
console.log(r.hits);
