// Deterministic async concurrency limiter and retry scheduler.
function tick(n) {
  let p = Promise.resolve();
  for (let i = 0; i < n; i++) p = p.then(() => {});
  return p;
}

class Pool {
  constructor(limit) {
    this.limit = limit;
    this.running = 0;
    this.maxRunning = 0;
    this.queue = [];
  }

  run(task) {
    return new Promise((resolve, reject) => {
      const exec = async () => {
        this.running++;
        if (this.running > this.maxRunning) this.maxRunning = this.running;
        try {
          resolve(await task());
        } catch (err) {
          reject(err);
        } finally {
          this.running--;
          if (this.queue.length > 0) {
            const next = this.queue.shift();
            next();
          }
        }
      };
      if (this.running < this.limit) {
        exec();
      } else {
        this.queue.push(exec);
      }
    });
  }
}

async function withRetry(fn, attempts) {
  let lastErr;
  for (let i = 1; i <= attempts; i++) {
    try {
      return await fn(i);
    } catch (e) {
      lastErr = e;
      await tick(1);
    }
  }
  throw lastErr;
}

async function main() {
  const pool = new Pool(2);
  const doneOrder = [];
  const jobs = [
    { id: "J1", ticks: 3, failUntil: 0 },
    { id: "J2", ticks: 1, failUntil: 2 },
    { id: "J3", ticks: 2, failUntil: 0 },
    { id: "J4", ticks: 1, failUntil: 5 },
    { id: "J5", ticks: 1, failUntil: 1 },
  ];

  const settled = await Promise.allSettled(
    jobs.map((job) =>
      pool.run(() =>
        withRetry(async (attempt) => {
          await tick(job.ticks);
          if (attempt <= job.failUntil) {
            throw new Error(job.id + ":fail#" + attempt);
          }
          doneOrder.push(job.id + "@" + attempt);
          return job.id + ":ok";
        }, 3)
      )
    )
  );

  console.log("maxRunning:", pool.maxRunning);
  console.log("doneOrder:", doneOrder.join(","));
  for (let i = 0; i < settled.length; i++) {
    const s = settled[i];
    console.log(
      jobs[i].id,
      s.status,
      s.status === "fulfilled" ? s.value : s.reason.message
    );
  }
}

main();
