// Async/await control flow: try/catch/finally, return await, class async methods.
const log = [];

async function returnVsReturnAwait(useAwait) {
  try {
    if (useAwait) {
      return await Promise.reject(new Error("err-await"));
    }
    return Promise.reject(new Error("err-no-await"));
  } catch (e) {
    log.push("caught-inside:" + e.message);
    return "handled";
  } finally {
    log.push("finally:useAwait=" + useAwait);
  }
}

async function finallyOverride() {
  try {
    await Promise.resolve();
    return "from-try";
  } finally {
    await Promise.resolve();
    return "from-finally";
  }
}

async function finallySuppressError() {
  try {
    await Promise.reject(new Error("suppressed"));
  } finally {
    return "saved";
  }
}

class Service {
  #prefix;
  constructor(prefix) {
    this.#prefix = prefix;
  }
  async compute(x) {
    const a = await Promise.resolve(x + 1);
    const b = await Promise.resolve(a * 2);
    return this.#prefix + ":" + b;
  }
  static async batch(svc, xs) {
    const out = [];
    for (const x of xs) {
      out.push(await svc.compute(x));
    }
    return out;
  }
}

async function main() {
  const a = await returnVsReturnAwait(true);
  log.push("a=" + a);

  try {
    await returnVsReturnAwait(false);
  } catch (e) {
    log.push("caught-outside:" + e.message);
  }

  log.push("override=" + (await finallyOverride()));
  log.push("suppress=" + (await finallySuppressError()));

  const svc = new Service("S");
  const batch = await Service.batch(svc, [1, 2, 3]);
  log.push("batch=" + batch.join(","));

  for (const line of log) console.log(line);
}

main();
