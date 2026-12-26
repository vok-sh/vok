// Custom Iterator subclass and iterable class with protocol closing on break/throw/return.
const closedLog = [];

class StepIterator extends Iterator {
  constructor(start, end, step = 1) {
    super();
    this.cur = start;
    this.end = end;
    this.step = step;
  }

  next() {
    if (this.cur >= this.end) return { done: true, value: undefined };
    const value = this.cur;
    this.cur += this.step;
    return { done: false, value };
  }

  return(val) {
    closedLog.push(`StepIterator@${this.cur}`);
    this.cur = this.end;
    return { done: true, value: val };
  }
}

class Range {
  constructor(start, end, step = 1) {
    this.start = start;
    this.end = end;
    this.step = step;
  }

  [Symbol.iterator]() {
    return new StepIterator(this.start, this.end, this.step);
  }
}

const r = new Range(0, 20, 3);
console.log("all:", [...r].join(","));
console.log("helper on subclass:", new StepIterator(1, 10, 2).map((x) => x * 2).toArray().join(","));

closedLog.length = 0;
const picked = [];
for (const v of new Range(10, 50, 5)) {
  picked.push(v);
  if (v === 20) break;
}
console.log("break:", picked.join(","), "closed:", closedLog.join(","));

closedLog.length = 0;
function findFirst() {
  for (const v of new Range(1, 10, 1)) {
    if (v === 4) return v * 10;
  }
  return -1;
}
console.log("return:", findFirst(), "closed:", closedLog.join(","));

closedLog.length = 0;
try {
  for (const v of new Range(1, 10, 1)) {
    if (v === 3) throw new Error("stop-loop");
  }
} catch (e) {
  console.log("throw:", e.message, "closed:", closedLog.join(","));
}

const iter = new StepIterator(1, 5, 1);
console.log("is Iterator:", iter instanceof Iterator, iter[Symbol.iterator]() === iter);
