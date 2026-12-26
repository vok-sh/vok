// Microtask ordering: Promise.then, async/await, queueMicrotask, nested chains.
const trace = [];
function log(tag) {
  trace.push(tag);
}

async function innerAsync(label) {
  log(label + ":start");
  const v = await Promise.resolve(label + ":val");
  log(label + ":after-await1:" + v);
  const w = await 42;
  log(label + ":after-await2:" + w);
  return label + ":done";
}

async function outerAsync() {
  log("outer:start");
  const p = innerAsync("inner");
  log("outer:after-call");
  const res = await p;
  log("outer:res=" + res);
  return "outer:done";
}

log("sync:1");

Promise.resolve()
  .then(() => {
    log("p1:then1");
    queueMicrotask(() => log("p1:qm-inside-then1"));
    return Promise.resolve("p1:nested");
  })
  .then((v) => {
    log("p1:then2:" + v);
  });

queueMicrotask(() => {
  log("qm:1");
  Promise.resolve().then(() => log("qm:1:then"));
});

const outerP = outerAsync();
outerP.then((v) => log("outerP:then:" + v));

Promise.resolve()
  .then(() => {
    log("p2:then1");
    throw new Error("boom");
  })
  .then(() => log("p2:skipped"))
  .catch((e) => {
    log("p2:caught:" + e.message);
    return "recovered";
  })
  .finally(() => {
    log("p2:finally");
    return "ignored-finally";
  })
  .then((v) => log("p2:after-finally:" + v));

async function chainAwait() {
  try {
    await Promise.reject(new Error("fail-1"));
  } catch (e) {
    log("chain:catch:" + e.message);
  } finally {
    log("chain:finally");
  }
  log("chain:after-try");
}
chainAwait();

log("sync:2");

// Drain microtasks via nested Promise.resolve turns before printing
Promise.resolve()
  .then(() => Promise.resolve())
  .then(() => Promise.resolve())
  .then(() => Promise.resolve())
  .then(() => Promise.resolve())
  .then(() => {
    for (let i = 0; i < trace.length; i++) {
      console.log(i + ":" + trace[i]);
    }
  });
