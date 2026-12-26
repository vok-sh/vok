// Promise combinators: all, allSettled, race, any, withResolvers, try.
async function run() {
  const r1 = await Promise.all([
    Promise.resolve(1),
    2,
    Promise.resolve(3).then((x) => x * 10),
  ]);
  console.log("all:", r1.join(","));

  const rEmpty = await Promise.all([]);
  console.log("all-empty:", rEmpty.length);

  try {
    await Promise.all([
      Promise.resolve("ok"),
      Promise.reject(new Error("first-err")),
      Promise.reject(new Error("second-err")),
    ]);
  } catch (e) {
    console.log("all-reject:", e.message);
  }

  const settled = await Promise.allSettled([
    Promise.resolve("a"),
    Promise.reject("b"),
    42,
    Promise.resolve().then(() => { throw new TypeError("c"); }),
  ]);
  for (const s of settled) {
    if (s.status === "fulfilled") {
      console.log("settled:ok:" + s.value);
    } else {
      const msg = s.reason instanceof Error ? s.reason.name + ":" + s.reason.message : String(s.reason);
      console.log("settled:err:" + msg);
    }
  }

  const raced = await Promise.race([
    Promise.resolve().then(() => "slow"),
    Promise.resolve("fast"),
  ]);
  console.log("race:", raced);

  const anyOk = await Promise.any([
    Promise.reject("e1"),
    Promise.resolve("win"),
    Promise.reject("e2"),
  ]);
  console.log("any-ok:", anyOk);

  try {
    await Promise.any([Promise.reject("x"), Promise.reject("y")]);
  } catch (e) {
    console.log("any-err:", e instanceof AggregateError, e.name, e.errors.join("|"));
  }

  try {
    await Promise.any([]);
  } catch (e) {
    console.log("any-empty:", e instanceof AggregateError, e.errors.length);
  }

  if (typeof Promise.withResolvers === "function") {
    const { promise, resolve } = Promise.withResolvers();
    resolve("resolved-via-helper");
    console.log("withResolvers:", await promise);
  } else {
    console.log("withResolvers:missing");
  }

  if (typeof Promise.try === "function") {
    const t1 = await Promise.try((a, b) => a + b, 17, 25);
    console.log("try-ok:", t1);
    try {
      await Promise.try(() => { throw new RangeError("sync-throw"); });
    } catch (e) {
      console.log("try-err:", e.name, e.message);
    }
  } else {
    console.log("try:missing");
  }
}

run();
