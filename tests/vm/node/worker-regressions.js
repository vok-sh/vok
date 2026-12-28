'use strict';

const { Worker, SHARE_ENV, markAsUntransferable, MessageChannel } = require('worker_threads');

async function main() {
  // 1. terminate() stops a tight loop on its own OS thread without freezing main.
  {
    const w = new Worker('while (true) {}', { eval: true });
    let timerRan = false;
    const code = await new Promise((resolve, reject) => {
      w.on('error', reject);
      setTimeout(() => {
        timerRan = true;
        w.terminate().then(resolve, reject);
      }, 40);
    });
    console.log('tight-loop-terminate:', timerRan, code);
  }

  // 2. terminate() interrupts a worker blocked in Atomics.wait.
  {
    const sab = new SharedArrayBuffer(8);
    const i32 = new Int32Array(sab);
    const w = new Worker(`
      const { parentPort, workerData } = require('worker_threads');
      const a = new Int32Array(workerData);
      Atomics.store(a, 1, 1);
      parentPort.postMessage('waiting');
      Atomics.wait(a, 0, 0);
    `, { eval: true, workerData: sab });
    const code = await new Promise((resolve, reject) => {
      w.on('error', reject);
      w.on('message', () => {
        setTimeout(() => {
          w.terminate().then(resolve, reject);
        }, 30);
      });
    });
    console.log('atomics-wait-terminate:', Atomics.load(i32, 1), code);
  }

  // 3. SharedArrayBuffer survives creator worker exit and GC (refcounted backing store).
  {
    const sab = await new Promise((resolve, reject) => {
      let received = null;
      const w = new Worker(`
        const { parentPort } = require('worker_threads');
        const b = new SharedArrayBuffer(64);
        const v = new Int32Array(b);
        for (let i = 0; i < 16; i++) v[i] = (i + 1) * 100;
        parentPort.postMessage(b);
      `, { eval: true });
      w.on('message', (m) => { received = m; });
      w.on('error', reject);
      w.on('exit', () => resolve(received));
    });
    // Allocate some garbage to exercise GC after creator VM retired.
    let sink = 0;
    for (let i = 0; i < 5000; i++) { sink += ({ a: i, b: [i, i + 1] }).a; }
    const view = new Int32Array(sab);
    console.log('sab-survives-exit:', sab.byteLength, view[0], view[15], sink > 0);
  }

  // 4. SHARE_ENV propagates mutations across parent and worker threads.
  {
    process.env.WT_REG_SHARED = 'before';
    const seen = await new Promise((resolve, reject) => {
      const w = new Worker(`
        const { parentPort } = require('worker_threads');
        const prev = process.env.WT_REG_SHARED;
        process.env.WT_REG_SHARED = 'after';
        process.env.WT_REG_ADDED = 'from-worker';
        parentPort.postMessage(prev);
      `, { eval: true, env: SHARE_ENV });
      let msg = '';
      w.on('message', (m) => { msg = m; });
      w.on('error', reject);
      w.on('exit', () => resolve(msg));
    });
    console.log('share-env:', seen, process.env.WT_REG_SHARED, process.env.WT_REG_ADDED);
    delete process.env.WT_REG_SHARED;
    delete process.env.WT_REG_ADDED;
  }

  // 5. markAsUntransferable rejects transfer with DataCloneError and preserves buffer.
  {
    const { port1, port2 } = new MessageChannel();
    const ab = new ArrayBuffer(16);
    markAsUntransferable(ab);
    let errName = 'none';
    try {
      port1.postMessage(ab, [ab]);
    } catch (e) {
      errName = e && e.name ? e.name : String(e);
    }
    port1.close();
    port2.close();
    console.log('untransferable:', errName, ab.byteLength);
  }

  // 6. Parent worker exiting terminates its unref()'d spinning child worker.
  {
    const code = await new Promise((resolve, reject) => {
      const w = new Worker(`
        const { Worker, parentPort } = require('worker_threads');
        const child = new Worker('while (true) {}', { eval: true });
        child.unref();
        parentPort.postMessage('parent-done');
      `, { eval: true });
      w.on('error', reject);
      w.on('exit', resolve);
    });
    console.log('unref-spinning-child:', code);
  }

  // 7. 16 concurrent OS-thread workers retiring cleanly without heap/IC corruption.
  {
    const res = await new Promise((resolve, reject) => {
      let sum = 0;
      let done = 0;
      for (let i = 1; i <= 16; i++) {
        const w = new Worker(`
          const { parentPort, workerData } = require('worker_threads');
          parentPort.postMessage(workerData * workerData);
        `, { eval: true, workerData: i });
        w.on('message', (v) => { sum += v; });
        w.on('error', reject);
        w.on('exit', (c) => {
          if (c !== 0) reject(new Error('bad exit ' + c));
          done++;
          if (done === 16) resolve([done, sum]);
        });
      }
    });
    console.log('concurrent-16:', res[0], res[1]);
  }

  // 8. Closing a MessagePort with unread queued messages closes transferred ports inside them.
  {
    const ch1 = new MessageChannel();
    const ch2 = new MessageChannel();
    const closed = new Promise((resolve) => {
      const t = setTimeout(() => resolve('timeout'), 1500);
      ch2.port2.on('close', () => {
        clearTimeout(t);
        resolve('closed');
      });
    });
    ch2.port2.start();
    ch1.port1.postMessage('drop-me', [ch2.port1]);
    ch1.port2.close();
    const status = await closed;
    ch1.port1.close();
    ch2.port2.close();
    console.log('dropped-transfer-port-close:', status);
  }

  // 9. Transfer list validation roots unvisited items across allocations/GC.
  {
    const ch = new MessageChannel();
    const gen = function* () {
      for (let i = 0; i < 6; i++) {
        const ab = new ArrayBuffer(16);
        new Uint8Array(ab)[0] = i + 10;
        yield ab;
      }
    };
    const received = new Promise((resolve) => {
      ch.port2.on('message', (m) => resolve(m));
    });
    ch.port2.start();
    ch.port1.postMessage('ok', gen());
    const val = await received;
    ch.port1.close();
    ch.port2.close();
    console.log('transfer-gc-roots:', val);
  }

  // 10. Concurrent SharedArrayBuffer.prototype.grow never shrinks or zeroes live bytes.
  {
    const sab = new SharedArrayBuffer(16, { maxByteLength: 4096 });
    const w = new Worker(`
      const { parentPort, workerData } = require('worker_threads');
      const sab = workerData;
      let ok = true;
      for (let n = 32; n <= 4096; n += 32) {
        try { sab.grow(n); } catch (e) { if (!(e instanceof RangeError)) ok = false; }
        const u8 = new Uint8Array(sab);
        if (u8.length < n) ok = false;
        u8[n - 1] = 77;
      }
      parentPort.postMessage(ok);
    `, { eval: true, workerData: sab });
    let prev = sab.byteLength;
    let mainOk = true;
    for (let n = 64; n <= 4096; n += 64) {
      try { sab.grow(n); } catch (e) { if (!(e instanceof RangeError)) mainOk = false; }
      const cur = sab.byteLength;
      if (cur < prev) mainOk = false;
      prev = cur;
      const u8 = new Uint8Array(sab);
      u8[n - 2] = 55;
    }
    const workerOk = await new Promise((resolve, reject) => {
      let ans = false;
      w.on('message', (v) => { ans = v; });
      w.on('error', reject);
      w.on('exit', () => resolve(ans));
    });
    const u8 = new Uint8Array(sab);
    let dataOk = true;
    for (let n = 32; n <= 4096; n += 32) {
      if (u8[n - 1] !== 77) dataOk = false;
      if (n % 64 === 0 && u8[n - 2] !== 55) dataOk = false;
    }
    console.log('concurrent-sab-grow:', sab.byteLength, mainOk, workerOk, dataOk);
  }
}

main().catch((e) => {
  console.error(e);
  process.exit(1);
});
