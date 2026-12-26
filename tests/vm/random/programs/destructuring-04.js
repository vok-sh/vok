// Functional closures: currying, memoization, transducers, and state machines.
function curry(fn) {
  return function curried(...args) {
    if (args.length >= fn.length) {
      return fn.apply(this, args);
    }
    return (...more) => curried.apply(this, args.concat(more));
  };
}

const add3 = curry((a, b, c) => a * 100 + b * 10 + c);
console.log("curry:", add3(1)(2)(3), add3(4, 5)(6), add3(7)(8, 9));

function memoize(fn) {
  const cache = new Map();
  let hits = 0;
  let misses = 0;
  const wrapped = (...args) => {
    const key = args.join("|");
    if (cache.has(key)) {
      hits++;
      return cache.get(key);
    }
    misses++;
    const res = fn(...args);
    cache.set(key, res);
    return res;
  };
  wrapped.stats = () => ({ hits, misses, size: cache.size });
  return wrapped;
}

const fib = memoize((n) => (n <= 1 ? n : fib(n - 1) + fib(n - 2)));
console.log("fib:", fib(15), fib(10));
const st = fib.stats();
console.log("stats:", st.hits, st.misses, st.size);

// Transducer pipeline using nested closures
const mapping = (f) => (step) => (acc, x) => step(acc, f(x));
const filtering = (pred) => (step) => (acc, x) => (pred(x) ? step(acc, x) : acc);
const compose = (...fns) => (x) => fns.reduceRight((v, f) => f(v), x);

const xf = compose(
  filtering((n) => n % 2 === 1),
  mapping((n) => n * n),
  filtering((n) => n > 10)
);

const result = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10].reduce(
  xf((acc, v) => {
    acc.push(v);
    return acc;
  }),
  []
);
console.log("transduce:", result.join(","));

// Closure-based state machine with undo history
function createCounter(initial = 0) {
  let value = initial;
  const history = [initial];
  return {
    add(n) {
      value += n;
      history.push(value);
      return value;
    },
    mul(n) {
      value *= n;
      history.push(value);
      return value;
    },
    undo() {
      if (history.length > 1) {
        history.pop();
        value = history[history.length - 1];
      }
      return value;
    },
    snapshot: () => ({ value, history: [...history] }),
  };
}

const c = createCounter(5);
c.add(3);
c.mul(4);
c.add(-2);
console.log("before-undo:", c.snapshot().value, c.snapshot().history.join(","));
c.undo();
c.undo();
console.log("after-undo:", c.snapshot().value, c.snapshot().history.join(","));
