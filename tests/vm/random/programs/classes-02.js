// Subclassing Array with Symbol.species, custom methods, and new.target checks.
class MetricList extends Array {
  constructor(...items) {
    super(...items);
    this.label = new.target.name;
  }

  sum() {
    let total = 0;
    for (let i = 0; i < this.length; i++) total += this[i];
    return total;
  }

  mean() {
    return this.length === 0 ? 0 : this.sum() / this.length;
  }

  percentile(p) {
    if (this.length === 0) return 0;
    const sorted = Array.from(this).sort((a, b) => a - b);
    const idx = Math.min(sorted.length - 1, Math.max(0, Math.floor((p / 100) * sorted.length)));
    return sorted[idx];
  }
}

class PlainDerivedList extends MetricList {
  static get [Symbol.species]() {
    return Array;
  }
}

class CustomSpeciesList extends MetricList {
  static get [Symbol.species]() {
    return MetricList;
  }
}

const m = new MetricList(10, 40, 20, 30, 50);
const doubled = m.map((x) => x * 2);
const filtered = m.filter((x) => x >= 25);
const sliced = m.slice(1, 4);

console.log("m:", m.label, Array.isArray(m), m instanceof MetricList, m.sum(), m.mean(), m.percentile(50));
console.log("doubled:", doubled instanceof MetricList, doubled.join(","), doubled.sum());
console.log("filtered:", filtered instanceof MetricList, filtered.join(","));
console.log("sliced:", sliced instanceof MetricList, sliced.join(","));

const p = new PlainDerivedList(3, 1, 4, 1, 5);
const pMapped = p.map((x) => x + 1);
const pConcat = p.concat([9, 2]);
console.log("plain:", p.label, p instanceof PlainDerivedList, pMapped instanceof PlainDerivedList, pMapped instanceof Array, pMapped.join(","));
console.log("concat:", pConcat instanceof PlainDerivedList, pConcat instanceof Array, pConcat.join(","));

const c = new CustomSpeciesList(2, 4, 6);
const cMapped = c.map((x) => x * x);
console.log("custom:", c instanceof CustomSpeciesList, cMapped instanceof CustomSpeciesList, cMapped instanceof MetricList, cMapped.sum());

const single = new MetricList(4);
console.log("single-arg length:", single.length, 0 in single);
single.push(7, 8);
console.log("after push:", single.length, single[4], single[5]);

const fromStatic = MetricList.from([5, 10, 15], (x) => x + 1);
const ofStatic = MetricList.of(9, 8, 7);
console.log("from:", fromStatic instanceof MetricList, fromStatic.sum());
console.log("of:", ofStatic instanceof MetricList, ofStatic.sum());
