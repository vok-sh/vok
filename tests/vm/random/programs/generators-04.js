// Iterator helpers: flatMap, reduce, forEach, some, every, find with early close.
const log = [];

function* tracked(items, tag) {
  try {
    for (const x of items) {
      log.push(`${tag}:${x}`);
      yield x;
    }
  } finally {
    log.push(`${tag}:closed`);
  }
}

const flat = tracked([1, 2, 3], "f")
  .flatMap((x) => [x, x * 10])
  .toArray();
console.log("flatMap:", flat.join(","));

const sum = tracked([2, 4, 6, 8], "r").reduce((acc, v, idx) => acc + v * (idx + 1), 0);
const sumNoInit = tracked([10, 20, 30], "r2").reduce((acc, v) => acc + v);
console.log("reduce:", sum, sumNoInit);

const seen = [];
tracked(["a", "b", "c"], "fe").forEach((v, i) => seen.push(`${i}:${v}`));
console.log("forEach:", seen.join(","));

log.length = 0;
const found = tracked([1, 3, 5, 8, 9, 11], "find").find((x) => x % 2 === 0);
console.log("find:", found, "log:", log.join(","));

log.length = 0;
const hasBig = tracked([2, 4, 12, 14, 16], "some").some((x) => x > 10);
console.log("some:", hasBig, "log:", log.join(","));

log.length = 0;
const allPos = tracked([5, 3, -1, 4, 2], "every").every((x) => x > 0);
console.log("every:", allPos, "log:", log.join(","));

log.length = 0;
const flatEarly = tracked([1, 2, 3, 4], "fe2")
  .flatMap((x) => tracked([x * 10, x * 10 + 1], `in${x}`))
  .take(3)
  .toArray();
console.log("flatEarly:", flatEarly.join(","), "log:", log.join(","));

try {
  tracked([], "empty").reduce((a, b) => a + b);
} catch (e) {
  console.log("empty reduce:", e.name);
}

// Chaining filter -> map -> drop -> take on Iterator.from
log.length = 0;
const chained = Iterator.from(tracked([1, 2, 3, 4, 5, 6, 7, 8], "ch"))
  .filter((x) => x % 2 === 0)
  .map((x) => x * x)
  .drop(1)
  .take(2)
  .toArray();
console.log("chained:", chained.join(","), "log:", log.join(","));
