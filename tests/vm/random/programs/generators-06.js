// Iterator closing in destructuring, Array.from, Map/Set construction, and throwing return().
const log = [];

function makeIterable(values, opts = {}) {
  return {
    [Symbol.iterator]() {
      let i = 0;
      return {
        next() {
          if (opts.throwAt === i) throw new TypeError("next-fail");
          if (i >= values.length) return { done: true, value: undefined };
          const v = values[i++];
          log.push(`next:${v}`);
          return { done: false, value: v };
        },
        return() {
          log.push(`return@${i}`);
          if (opts.throwOnReturn) throw new RangeError("return-fail");
          return { done: true, value: undefined };
        },
      };
    },
  };
}

const [a, b] = makeIterable([10, 20, 30, 40]);
console.log("destruct:", a, b, "log:", log.join(","));

log.length = 0;
const [x, ...rest] = makeIterable([1, 2, 3]);
console.log("rest:", x, rest.join(","), "log:", log.join(","));

log.length = 0;
try {
  Array.from(makeIterable([1, 2, 3, 4]), (v) => {
    if (v === 2) throw new Error("map-stop");
    return v * 10;
  });
} catch (e) {
  console.log("Array.from throw:", e.message, "log:", log.join(","));
}

log.length = 0;
try {
  new Map(makeIterable([["k1", 1], "not-an-entry", ["k2", 2]]));
} catch (e) {
  console.log("Map bad entry:", e.name, "log:", log.join(","));
}

// Body error takes precedence over return() error.
log.length = 0;
try {
  for (const v of makeIterable([1, 2, 3], { throwOnReturn: true })) {
    if (v === 2) throw new Error("body-err");
  }
} catch (e) {
  console.log("body wins:", e.name, e.message, "log:", log.join(","));
}

// Break propagates return() error.
log.length = 0;
try {
  for (const v of makeIterable([1, 2, 3], { throwOnReturn: true })) {
    if (v === 2) break;
  }
} catch (e) {
  console.log("break return err:", e.name, e.message, "log:", log.join(","));
}
