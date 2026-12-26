// Lazy prime generator, Fibonacci stream, and sliding window combinator.
function* fibonacci() {
  let a = 0;
  let b = 1;
  while (true) {
    yield a;
    [a, b] = [b, a + b];
  }
}

function* primes() {
  const found = [];
  let candidate = 2;
  while (true) {
    let isPrime = true;
    for (const p of found) {
      if (p * p > candidate) break;
      if (candidate % p === 0) {
        isPrime = false;
        break;
      }
    }
    if (isPrime) {
      found.push(candidate);
      yield candidate;
    }
    candidate++;
  }
}

function* windows(iterable, size) {
  const buf = [];
  for (const item of iterable) {
    buf.push(item);
    if (buf.length > size) buf.shift();
    if (buf.length === size) yield buf.slice();
  }
}

function* zip(iterA, iterB) {
  const a = iterA[Symbol.iterator]();
  const b = iterB[Symbol.iterator]();
  try {
    while (true) {
      const ra = a.next();
      const rb = b.next();
      if (ra.done || rb.done) return;
      yield [ra.value, rb.value];
    }
  } finally {
    if (typeof a.return === "function") a.return();
    if (typeof b.return === "function") b.return();
  }
}

const first10Fib = fibonacci().take(10).toArray();
const first12Primes = primes().take(12).toArray();
console.log("fib:", first10Fib.join(","));
console.log("primes:", first12Primes.join(","));

const primeGaps = windows(primes().take(10), 2)
  .map(([p1, p2]) => p2 - p1)
  .toArray();
console.log("prime gaps:", primeGaps.join(","));

const paired = zip(fibonacci(), primes())
  .take(8)
  .map(([f, p]) => `${f}/${p}`)
  .toArray();
console.log("zipped:", paired.join(" "));

const evenFibSum = fibonacci()
  .filter((x) => x % 2 === 0)
  .take(7)
  .reduce((a, b) => a + b, 0);
console.log("even fib sum:", evenFibSum);
