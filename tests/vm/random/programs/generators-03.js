// Iterator helpers: Iterator.from, map, filter, take, drop, and toArray on infinite sources.
function* naturals(start = 1) {
  let n = start;
  try {
    while (true) {
      yield n++;
    }
  } finally {
    closed.push(`naturals(${start})@${n}`);
  }
}

const closed = [];

const res1 = naturals(1)
  .filter((x) => x % 2 === 1)
  .map((x, idx) => `${idx}:${x * x}`)
  .drop(2)
  .take(5)
  .toArray();
console.log("pipeline1:", res1.join(", "));
console.log("closed1:", closed.join(", "));

closed.length = 0;
const rawIter = {
  i: 10,
  next() {
    if (this.i > 16) return { done: true, value: undefined };
    return { done: false, value: this.i++ };
  },
  return() {
    closed.push(`raw@${this.i}`);
    return { done: true, value: undefined };
  },
};

const res2 = Iterator.from(rawIter)
  .map((x) => x * 3)
  .filter((x) => x % 2 === 0)
  .take(2)
  .toArray();
console.log("from raw:", res2.join(", "));
console.log("closed2:", closed.join(", "));

const strRes = Iterator.from("abcdefg")
  .drop(1)
  .filter((ch) => ch !== "d")
  .map((ch, i) => `${i}=${ch.toUpperCase()}`)
  .take(4)
  .toArray();
console.log("from string:", strRes.join(" "));

const emptyTake = naturals(100).take(0).toArray();
console.log("take0:", emptyTake.length, "closed:", closed.slice(-1)[0]);

const setRes = Iterator.from(new Set([5, 10, 15, 20, 25]))
  .drop(1)
  .take(3)
  .map((v) => v + 1)
  .toArray();
console.log("from set:", setRes.join(","));

try {
  naturals(1).take(-1);
} catch (e) {
  console.log("neg take:", e.name);
}

try {
  naturals(1).drop(-2);
} catch (e) {
  console.log("neg drop:", e.name);
}
