// Well-known symbols: toPrimitive, toStringTag, hasInstance, isConcatSpreadable.
class Money {
  constructor(amount, currency) {
    this.amount = amount;
    this.currency = currency;
  }
  [Symbol.toPrimitive](hint) {
    if (hint === "number") return this.amount;
    if (hint === "string") return `${this.currency} ${this.amount.toFixed(2)}`;
    return this.amount;
  }
  get [Symbol.toStringTag]() {
    return "Money";
  }
}

const m1 = new Money(25.5, "USD");
const m2 = new Money(14.5, "USD");
console.log("num:", +m1, m1 * 2, m1 + m2);
console.log("str:", `${m1}`, String(m2));
console.log("tag:", Object.prototype.toString.call(m1));

// Symbol.toPrimitive returning non-primitive throws TypeError
const badPrim = {
  [Symbol.toPrimitive]() {
    return {};
  },
};
try {
  +badPrim;
  console.log("badPrim:ok");
} catch (e) {
  console.log("badPrim:", e instanceof TypeError);
}

// Symbol.hasInstance
class EvenNumber {
  static [Symbol.hasInstance](x) {
    return typeof x === "number" && x % 2 === 0;
  }
}
console.log("hasInst:", 4 instanceof EvenNumber, 5 instanceof EvenNumber, "4" instanceof EvenNumber);

// Symbol.isConcatSpreadable
const spreadableObj = {
  0: "a",
  1: "b",
  length: 2,
  [Symbol.isConcatSpreadable]: true,
};
const nonSpreadableArr = [10, 20];
nonSpreadableArr[Symbol.isConcatSpreadable] = false;

const c1 = [1].concat(spreadableObj, [2]);
console.log("concat1:", JSON.stringify(c1));
const c2 = [1].concat(nonSpreadableArr, [2]);
console.log("concat2:", JSON.stringify(c2));

// Symbol.toStringTag on plain object and subclass
const tagged = { [Symbol.toStringTag]: "CustomBox" };
console.log("plainTag:", Object.prototype.toString.call(tagged));
