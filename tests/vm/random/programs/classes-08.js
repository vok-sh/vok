// Subclassing Promise with private ids, static tracking, and microtask order.
class TrackedPromise extends Promise {
  static #nextId = 1;
  static created = [];
  #id;

  constructor(executor) {
    super(executor);
    this.#id = TrackedPromise.#nextId++;
    TrackedPromise.created.push(this.#id);
  }

  get id() {
    return this.#id;
  }

  static of(value) {
    return new TrackedPromise((resolve) => resolve(value));
  }
}

class PlainSpeciesPromise extends TrackedPromise {
  static get [Symbol.species]() {
    return Promise;
  }
}

async function main() {
  const p1 = TrackedPromise.of(10);
  const p2 = p1.then((v) => v + 5);
  const p3 = p2.then((v) => v * 2);

  console.log("instances:", p1 instanceof TrackedPromise, p2 instanceof TrackedPromise, p3 instanceof TrackedPromise);
  console.log("ids:", p1.id, p2.id, p3.id);

  const res = await p3;
  console.log("result:", res);

  const f1 = new TrackedPromise((_, reject) => reject(new Error("boom")));
  const f2 = f1.catch((e) => `recovered:${e.message}`);
  const f3 = f2.finally(() => {
    console.log("finally ran");
  });
  console.log("recovery:", f2 instanceof TrackedPromise, f3 instanceof TrackedPromise, await f3);

  const sp1 = new PlainSpeciesPromise((r) => r(7));
  const sp2 = sp1.then((x) => x + 1);
  console.log("species:", sp1 instanceof PlainSpeciesPromise, sp2 instanceof PlainSpeciesPromise, sp2 instanceof Promise, await sp2);

  const allRes = await TrackedPromise.all([TrackedPromise.of("a"), TrackedPromise.of("b")]);
  console.log("all:", allRes.join(","));

  const raceRes = await TrackedPromise.race([
    TrackedPromise.of("winner"),
    new TrackedPromise((r) => Promise.resolve().then(() => r("late"))),
  ]);
  console.log("race:", raceRes);
  console.log("total tracked:", TrackedPromise.created.length);
}

main();
