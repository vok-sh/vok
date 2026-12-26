// Destructuring with side-effecting targets, getters, and iterator protocol.
const trace = [];

function makeTarget(name) {
  return {
    set v(val) {
      trace.push("set:" + name + "=" + val);
      this._v = val;
    },
    get v() {
      return this._v;
    },
  };
}

const t1 = makeTarget("t1");
const t2 = makeTarget("t2");
const t3 = makeTarget("t3");

function getTarget(name, t) {
  trace.push("ref:" + name);
  return t;
}

const source = {
  get first() {
    trace.push("read:first");
    return 10;
  },
  get second() {
    trace.push("read:second");
    return undefined;
  },
  get third() {
    trace.push("read:third");
    return 30;
  },
};

({
  first: getTarget("t1", t1).v,
  second: getTarget("t2", t2).v = (trace.push("default:t2"), 20),
  third: getTarget("t3", t3).v,
} = source);

console.log("targets:", t1.v, t2.v, t3.v);
console.log("obj-trace:", trace.join(" -> "));

// Array destructuring assignment evaluation order with custom iterator
const iterTrace = [];
const iterable = {
  [Symbol.iterator]() {
    let i = 0;
    const items = [100, undefined, 300, 400];
    return {
      next() {
        iterTrace.push("next:" + i);
        if (i < items.length) return { value: items[i++], done: false };
        return { value: undefined, done: true };
      },
      return() {
        iterTrace.push("return:" + i);
        return { value: undefined, done: true };
      },
    };
  },
};

const arr = [0, 0, 0];
function idx(n) {
  iterTrace.push("idx:" + n);
  return n;
}
[arr[idx(0)], arr[idx(1)] = (iterTrace.push("def:1"), 200)] = iterable;
console.log("arr:", arr.join(","));
console.log("iter-trace:", iterTrace.join(" -> "));

// Empty array pattern still gets iterator and closes it
const emptyTrace = [];
const emptyIter = {
  [Symbol.iterator]() {
    emptyTrace.push("open");
    return {
      next() { emptyTrace.push("next"); return { done: true }; },
      return() { emptyTrace.push("close"); return { done: true }; },
    };
  },
};
[] = emptyIter;
console.log("empty:", emptyTrace.join(","));
