// Async generators, for-await-of, yield*, return/throw cleanup.
const events = [];

function* syncSource() {
  events.push("sync:start");
  try {
    yield "s1";
    yield Promise.resolve("s2");
    yield "s3";
  } finally {
    events.push("sync:finally");
  }
}

async function* asyncSource(prefix, count) {
  events.push(prefix + ":start");
  try {
    for (let i = 1; i <= count; i++) {
      const v = await Promise.resolve(prefix + ":" + i);
      yield v;
    }
    return prefix + ":ret";
  } finally {
    events.push(prefix + ":finally");
  }
}

async function* combined() {
  const r1 = yield* asyncSource("A", 2);
  events.push("got-r1:" + r1);
  yield* syncSource();
  const r2 = yield* asyncSource("B", 3);
  events.push("got-r2:" + r2);
}

async function* catchable() {
  try {
    yield 10;
    yield 20;
  } catch (e) {
    events.push("catchable:caught:" + e.message);
    yield 99;
  } finally {
    events.push("catchable:finally");
  }
}

async function main() {
  const out1 = [];
  for await (const item of combined()) {
    out1.push(item);
  }
  console.log("full:", out1.join(","));

  const out2 = [];
  for await (const item of combined()) {
    out2.push(item);
    if (out2.length === 4) break;
  }
  console.log("early-break:", out2.join(","));

  const g = catchable();
  console.log("c1:", JSON.stringify(await g.next()));
  console.log("c2:", JSON.stringify(await g.throw(new Error("inject"))));
  console.log("c3:", JSON.stringify(await g.next()));

  const g2 = asyncSource("C", 5);
  console.log("r1:", JSON.stringify(await g2.next()));
  console.log("r2:", JSON.stringify(await g2.return("early-stop")));
  console.log("r3:", JSON.stringify(await g2.next()));

  console.log("events:", events.join(" | "));
}

main();
