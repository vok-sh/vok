// AbortController and AbortSignal propagation and cancellable workflow.
const log = [];

async function step(name, signal) {
  signal.throwIfAborted();
  log.push("step:" + name + ":begin");
  await Promise.resolve();
  signal.throwIfAborted();
  log.push("step:" + name + ":end");
  return name.toUpperCase();
}

async function runPipeline(items, signal) {
  const results = [];
  for (const item of items) {
    results.push(await step(item, signal));
  }
  return results;
}

async function main() {
  const ac1 = new AbortController();
  const s1 = ac1.signal;
  console.log("init:", s1.aborted);

  s1.addEventListener("abort", () => {
    log.push("listener1:aborted=" + s1.aborted + ":reason=" + s1.reason);
  });
  s1.addEventListener("abort", () => {
    log.push("listener2:once");
  }, { once: true });

  const p = runPipeline(["a", "b", "c"], s1).catch((err) => {
    log.push("pipeline:err=" + err);
    return ["cancelled"];
  });

  await Promise.resolve();
  ac1.abort("user-cancel");
  ac1.abort("second-ignored");
  console.log("after-abort:", s1.aborted, s1.reason);

  const res = await p;
  console.log("res:", res.join(","));

  const pre = AbortSignal.abort("already-dead");
  console.log("pre:", pre.aborted, pre.reason);
  try {
    pre.throwIfAborted();
  } catch (e) {
    console.log("pre-throw:", e);
  }

  if (typeof AbortSignal.any === "function") {
    const a = new AbortController();
    const b = new AbortController();
    const merged = AbortSignal.any([a.signal, b.signal]);
    merged.addEventListener("abort", () => log.push("merged:" + merged.reason));
    console.log("merged-before:", merged.aborted);
    b.abort("b-stopped");
    a.abort("a-stopped");
    console.log("merged-after:", merged.aborted, merged.reason);
  } else {
    console.log("any:missing");
  }

  const acDefault = new AbortController();
  acDefault.abort();
  console.log("default-reason:", acDefault.signal.reason && acDefault.signal.reason.name);

  console.log("log:", log.join(" ; "));
}

main();
