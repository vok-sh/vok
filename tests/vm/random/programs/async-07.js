// Custom Symbol.asyncIterator pipeline: map, filter, batch, take, cleanup.
const closed = [];

function makeAsyncRange(name, start, end) {
  return {
    [Symbol.asyncIterator]() {
      let cur = start;
      return {
        async next() {
          await Promise.resolve();
          if (cur <= end) {
            return { value: cur++, done: false };
          }
          return { value: undefined, done: true };
        },
        async return() {
          closed.push(name + "@" + cur);
          return { value: undefined, done: true };
        },
      };
    },
  };
}

async function* asyncMap(src, fn) {
  for await (const x of src) {
    yield await fn(x);
  }
}

async function* asyncFilter(src, pred) {
  for await (const x of src) {
    if (await pred(x)) yield x;
  }
}

async function* asyncBatch(src, size) {
  let buf = [];
  for await (const x of src) {
    buf.push(x);
    if (buf.length === size) {
      yield buf;
      buf = [];
    }
  }
  if (buf.length > 0) yield buf;
}

async function* asyncTake(src, n) {
  let count = 0;
  for await (const x of src) {
    yield x;
    if (++count >= n) return;
  }
}

async function main() {
  const pipeline = asyncTake(
    asyncBatch(
      asyncMap(
        asyncFilter(makeAsyncRange("R1", 1, 20), (x) => x % 2 === 1),
        (x) => x * x
      ),
      2
    ),
    3
  );

  const batches = [];
  for await (const b of pipeline) {
    batches.push("[" + b.join(",") + "]");
  }
  console.log("batches:", batches.join(" "));
  console.log("closed:", closed.join(","));

  // Full drain of odd batch size
  const allBatches = [];
  for await (const b of asyncBatch(makeAsyncRange("R2", 1, 5), 2)) {
    allBatches.push("[" + b.join(",") + "]");
  }
  console.log("full:", allBatches.join(" "));
  console.log("closed2:", closed.join(","));
}

main();
