function runCase(name, fn) {
  const log = [];
  try {
    const out = fn(log);
    console.log(name, "ret", out, log.join(","));
  } catch (e) {
    console.log(name, "throw", e.name, log.join(","));
  }
}

// 1. Throw before a nested try/finally-with-return inside an outer finally (copied for inner return).
runCase("before-nested", (log) => {
  try {
    try {
      log.push("t1");
      return "s";
    } catch (e) {
      log.push("c1:" + e.name);
      return "r";
    } finally {
      log.push("f1");
    }
  } finally {
    (null).x;
    try {
      return "x";
    } finally {
      log.push("fn");
    }
  }
});

// 2. Throw after a nested try/finally-with-return inside an outer finally.
runCase("after-nested", (log) => {
  try {
    try {
      log.push("t1");
      return "s";
    } catch (e) {
      log.push("c1:" + e.name);
      return "r";
    } finally {
      log.push("f1");
    }
  } finally {
    log.push("f0-pre");
    try {
      if (false) return "x";
    } finally {
      log.push("fn");
    }
    throw new TypeError("boom");
  }
});

// 3. Outer finally begins directly with a nested try/catch/finally (pc matches enclosing open hole start).
runCase("leading-nested-try", (log) => {
  try {
    try {
      log.push("t1");
      return "s";
    } catch (e) {
      log.push("c1:" + e.name);
      return "r";
    } finally {
      log.push("f1");
    }
  } finally {
    try {
      log.push("nt");
      throw new RangeError("inner");
    } catch (e) {
      log.push("nc:" + e.name);
      if (false) return "y";
    } finally {
      log.push("nf");
    }
    throw new TypeError("after");
  }
});

// 4. Three-level nesting: middle finally throws before vs after a return that runs outer finally.
for (const when of ["mid-throw", "outer-throw"]) {
  runCase("three-level-" + when, (log) => {
    try {
      try {
        try {
          log.push("t2");
          return "a";
        } catch (e) {
          log.push("c2:" + e.name);
        } finally {
          log.push("f2");
        }
      } catch (e) {
        log.push("c1:" + e.name);
        return "from-c1";
      } finally {
        log.push("f1");
        if (when === "mid-throw") throw new RangeError("mid");
        try {
          return "from-f1";
        } finally {
          log.push("f1-nested");
        }
      }
    } catch (e) {
      log.push("c0:" + e.name);
      return "from-c0";
    } finally {
      log.push("f0");
      if (when === "outer-throw") throw new TypeError("outer");
    }
  });
}

// 5. Labeled break inside inner finally runs outer finally containing nested try/finally.
runCase("break-nested", (log) => {
  L: for (let i = 0; i < 1; i++) {
    try {
      try {
        log.push("t1");
        return "a";
      } catch (e) {
        log.push("c1:" + e.name);
      } finally {
        log.push("f1");
        break L;
      }
    } catch (e) {
      log.push("c0:" + e.name);
    } finally {
      log.push("f0");
      try {
        if (false) return "z";
      } finally {
        log.push("f0-nested");
      }
      throw new TypeError("f0-boom");
    }
  }
  return "done";
});

// 6. Break out of for-of inside finally runs iterator close and does not corrupt enclosing catch holes.
runCase("for-of-in-finally", (log) => {
  const iter = {
    [Symbol.iterator]() {
      return {
        next() { return { value: 1, done: false }; },
        return() { log.push("iter-close"); return { value: undefined, done: true }; }
      };
    }
  };
  try {
    try {
      log.push("t1");
      return "a";
    } catch (e) {
      log.push("c1:" + e.name);
    } finally {
      log.push("f1");
    }
  } finally {
    for (const x of iter) {
      log.push("loop:" + x);
      break;
    }
    throw new TypeError("after-iter");
  }
});
