const trace = [];
const t1 = { set v(x) { trace.push("set1:" + x); } };
const t2 = { set v(x) { trace.push("set2:" + x); } };
function ref(name, o) { trace.push("ref:" + name); return o; }
const src = {
  get a() { trace.push("get:a"); return 1; },
  get b() { trace.push("get:b"); return undefined; },
};
({ a: ref("t1", t1).v, b: ref("t2", t2).v = (trace.push("def:b"), 2) } = src);
console.log(trace.join(","));

const it = [];
const iterable = {
  [Symbol.iterator]() {
    let i = 0;
    const vals = [10, undefined, 30];
    return {
      next() { it.push("next:" + i); return i < vals.length ? { value: vals[i++], done: false } : { value: undefined, done: true }; },
      return() { it.push("ret:" + i); return { value: undefined, done: true }; },
    };
  },
};
const arr = [0, 0];
function idx(n) { it.push("idx:" + n); return n; }
[arr[idx(0)], arr[idx(1)] = (it.push("def:1"), 20)] = iterable;
console.log(arr.join(","), it.join(","));
