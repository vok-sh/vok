// Promise resolution procedure with custom thenables and edge cases.
async function main() {
  const out = [];

  const basicThenable = {
    then(resolve) {
      out.push("basic:called");
      resolve("basic-ok");
    },
  };
  out.push("basic:res=" + (await Promise.resolve(basicThenable)));

  const doubleThenable = {
    then(resolve, reject) {
      resolve("first");
      resolve("second");
      reject(new Error("late-err"));
      throw new Error("throw-after-resolve");
    },
  };
  out.push("double:res=" + (await Promise.resolve(doubleThenable)));

  const throwBeforeResolve = {
    then() {
      throw new Error("sync-then-boom");
    },
  };
  try {
    await Promise.resolve(throwBeforeResolve);
  } catch (e) {
    out.push("throwBefore:" + e.message);
  }

  const getterThrows = {};
  Object.defineProperty(getterThrows, "then", {
    get() {
      throw new TypeError("getter-boom");
    },
  });
  try {
    await Promise.resolve(getterThrows);
  } catch (e) {
    out.push("getterThrows:" + e.name + ":" + e.message);
  }

  const nestedThenable = {
    then(resolve) {
      resolve({
        then(res2) {
          res2(Promise.resolve("deep-value"));
        },
      });
    },
  };
  out.push("nested:" + (await nestedThenable));

  // Self-resolution must reject with TypeError
  let resSelf;
  const selfP = new Promise((r) => { resSelf = r; });
  resSelf(selfP);
  try {
    await selfP;
  } catch (e) {
    out.push("self:" + (e instanceof TypeError));
  }

  // Non-function then is treated as plain object
  const plainWithThen = { then: 123, value: "plain" };
  const gotPlain = await Promise.resolve(plainWithThen);
  out.push("plain:" + gotPlain.then + ":" + gotPlain.value);

  // Returning rejected promise from finally overrides fulfillment
  try {
    await Promise.resolve("ok").finally(() => Promise.reject(new Error("fin-rej")));
  } catch (e) {
    out.push("fin-rej:" + e.message);
  }

  for (const line of out) console.log(line);
}

main();
