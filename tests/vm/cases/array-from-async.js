async function* gen() {
  yield 1;
  yield Promise.resolve(2);
  yield 3;
}

async function run() {
  const a = await Array.fromAsync(gen());
  console.log("gen:", a.join(","));

  const b = await Array.fromAsync([Promise.resolve(10), 20], async (v, i) => v + i);
  console.log("mapped:", b.join(","));

  const c = await Array.fromAsync({ length: 3, 0: Promise.resolve("a"), 1: "b", 2: "c" });
  console.log("arraylike:", c.join(","));

  let closed = false;
  const iterable = {
    [Symbol.iterator]() {
      let i = 0;
      return {
        next() {
          i++;
          if (i === 1) return { value: Promise.reject("boom"), done: false };
          return { value: undefined, done: true };
        },
        return() {
          closed = true;
          return { value: undefined, done: true };
        }
      };
    }
  };
  try {
    await Array.fromAsync(iterable);
  } catch (e) {
    console.log("rejected:", e, "closed:", closed);
  }

  // GC stress: allocate inside mapfn across async steps
  const big = await Array.fromAsync(Array.from({ length: 40 }, (_, i) => i), async (v, i) => {
    const tmp = [v, i, { x: v * 2 }];
    return tmp[2].x;
  });
  console.log("stress:", big.length, big[0], big[39]);
}

run();

async function runFromSyncClose() {
  // AsyncFromSyncIteratorContinuation: done read before value, and sync throw in PromiseResolve closes sync iterator
  const log = [];
  const boom = new Error("ctor-boom");
  const bad = Promise.resolve(1);
  Object.defineProperty(bad, "constructor", { get() { throw boom; } });
  let step = 0;
  const syncIter = {
    [Symbol.iterator]() { return this; },
    next() {
      if (step++ > 0) return { done: true, value: undefined };
      return {
        get done() { log.push("done"); return false; },
        get value() { log.push("value"); return bad; }
      };
    },
    return() {
      log.push("closed");
      throw new Error("ignored-close-error");
    }
  };
  try {
    for await (const _ of syncIter) { log.push("body"); }
    console.log("fromSync-close: resolved");
  } catch (e) {
    console.log("fromSync-close:", e === boom, "log:", log.join(","));
  }
}

runFromSyncClose();
