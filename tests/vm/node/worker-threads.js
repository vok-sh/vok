'use strict';

const {
  Worker,
  isMainThread,
  parentPort,
  threadId,
  workerData,
  MessageChannel,
  BroadcastChannel,
  resourceLimits,
} = require('worker_threads');

async function main() {
  console.log('main:', isMainThread, threadId, Object.keys(resourceLimits).length);

  // 1. Basic eval worker, workerData, online/message/exit, resourceLimits
  await new Promise((resolve, reject) => {
    const events = [];
    const w = new Worker(`
      const wt = require('worker_threads');
      wt.parentPort.postMessage({
        isMain: wt.isMainThread,
        tidPositive: wt.threadId > 0,
        data: wt.workerData,
        hasLimits: wt.resourceLimits.maxOldGenerationSizeMb === 64,
      });
    `, {
      eval: true,
      workerData: { n: 42, arr: [1, 2, 3] },
      resourceLimits: { maxOldGenerationSizeMb: 64 },
    });
    w.on('online', () => events.push('online'));
    w.on('message', (m) => {
      events.push('msg');
      console.log('basic:', m.isMain, m.tidPositive, m.data.n, m.data.arr.join(','), m.hasLimits, w.resourceLimits.maxOldGenerationSizeMb);
    });
    w.on('error', reject);
    w.on('exit', (code) => {
      events.push('exit:' + code);
      console.log('basic-events:', events.join(','));
      resolve();
    });
  });

  // 2. Exit code via process.exit(7)
  await new Promise((resolve, reject) => {
    const w = new Worker('process.exit(7);', { eval: true });
    w.on('error', reject);
    w.on('exit', (code) => {
      console.log('exit-code:', code);
      resolve();
    });
  });

  // 3. terminate() returns exit code 1
  await new Promise(async (resolve, reject) => {
    const w = new Worker(`
      const { parentPort } = require('worker_threads');
      parentPort.postMessage('ready');
      setInterval(() => {}, 1000);
    `, { eval: true });
    w.on('error', reject);
    w.on('message', async (m) => {
      const code = await w.terminate();
      console.log('terminated:', m, code);
      resolve();
    });
  });

  // 4. Custom env isolation
  process.env.VOK_WT_TEST_MAIN = 'parent';
  await new Promise((resolve, reject) => {
    const w = new Worker(`
      const { parentPort } = require('worker_threads');
      parentPort.postMessage({ custom: process.env.CUSTOM_K, main: process.env.VOK_WT_TEST_MAIN || 'none' });
    `, { eval: true, env: { CUSTOM_K: 'hello' } });
    w.on('message', (m) => console.log('env:', m.custom, m.main));
    w.on('error', reject);
    w.on('exit', () => resolve());
  });

  // 5. stdio: stdin, stdout, stderr
  await new Promise((resolve, reject) => {
    const w = new Worker(`
      process.stdout.write('out-1\\n');
      process.stderr.write('err-1\\n');
      let buf = '';
      process.stdin.setEncoding('utf8');
      process.stdin.on('data', (c) => { buf += c; });
      process.stdin.on('end', () => {
        process.stdout.write('echo:' + buf.trim() + '\\n');
      });
    `, { eval: true, stdin: true, stdout: true, stderr: true });
    let out = '';
    let err = '';
    w.stdout.setEncoding('utf8');
    w.stderr.setEncoding('utf8');
    w.stdout.on('data', (c) => { out += c; });
    w.stderr.on('data', (c) => { err += c; });
    w.stdin.end('ping-stdin\n');
    w.on('error', reject);
    w.on('exit', (code) => {
      console.log('stdio:', code, JSON.stringify(out), JSON.stringify(err));
      resolve();
    });
  });

  // 6. Cross-thread SharedArrayBuffer + Atomics.wait / notify
  await new Promise((resolve, reject) => {
    const sab = new SharedArrayBuffer(16);
    const i32 = new Int32Array(sab);
    const w = new Worker(`
      const { workerData, parentPort } = require('worker_threads');
      const a = new Int32Array(workerData);
      Atomics.store(a, 0, 1);
      Atomics.notify(a, 0, 1);
      const res = Atomics.wait(a, 1, 0, 5000);
      const v = Atomics.add(a, 2, 10);
      parentPort.postMessage({ res, prev: v, now: Atomics.load(a, 2) });
    `, { eval: true, workerData: sab });
    Atomics.wait(i32, 0, 0, 5000);
    Atomics.store(i32, 2, 5);
    Atomics.store(i32, 1, 99);
    const woken = Atomics.notify(i32, 1, 1);
    w.on('message', (m) => console.log('atomics:', m.res === 'ok' || m.res === 'not-equal', woken >= 0 && woken <= 1, m.prev, m.now, Atomics.load(i32, 2)));
    w.on('error', reject);
    w.on('exit', () => resolve());
  });

  // 7. Cross-thread ArrayBuffer transfer & MessagePort transfer
  await new Promise((resolve, reject) => {
    const ab = new ArrayBuffer(4);
    new Uint8Array(ab).set([10, 20, 30, 40]);
    const { port1, port2 } = new MessageChannel();
    const w = new Worker(`
      const { parentPort } = require('worker_threads');
      parentPort.once('message', ({ buf, port }) => {
        const u = new Uint8Array(buf);
        let sum = 0;
        for (let i = 0; i < u.length; i++) sum += u[i];
        port.postMessage('sum=' + sum);
        port.close();
      });
    `, { eval: true });
    w.postMessage({ buf: ab, port: port2 }, [ab, port2]);
    console.log('transferred-detached:', ab.byteLength);
    port1.once('message', (m) => {
      console.log('port-reply:', m);
      port1.close();
    });
    w.on('error', reject);
    w.on('exit', () => resolve());
  });

  // 8. Cross-thread BroadcastChannel
  await new Promise((resolve, reject) => {
    const bc = new BroadcastChannel('vok-wt-bc');
    bc.onmessage = (ev) => {
      console.log('bc-cross:', ev.data);
      bc.close();
    };
    const w = new Worker(`
      const { BroadcastChannel } = require('worker_threads');
      const c = new BroadcastChannel('vok-wt-bc');
      c.postMessage('from-worker');
      c.close();
    `, { eval: true });
    w.on('error', reject);
    w.on('exit', () => resolve());
  });

  // 9. Error crossing threads
  await new Promise((resolve) => {
    const w = new Worker(`throw new TypeError('worker-boom');`, { eval: true });
    let errInfo = '';
    w.on('error', (err) => {
      errInfo = (err instanceof Error) + ':' + err.name + ':' + err.message;
    });
    w.on('exit', (code) => {
      console.log('worker-error:', errInfo, code);
      resolve();
    });
  });

  // 10. Nested worker
  await new Promise((resolve, reject) => {
    const w = new Worker(`
      const { Worker, parentPort } = require('worker_threads');
      const child = new Worker(\`
        const { parentPort, workerData } = require('worker_threads');
        parentPort.postMessage(workerData * 2);
      \`, { eval: true, workerData: 21 });
      child.on('message', (v) => parentPort.postMessage(v));
    `, { eval: true });
    w.on('message', (v) => console.log('nested:', v));
    w.on('error', reject);
    w.on('exit', (code) => {
      console.log('nested-exit:', code);
      resolve();
    });
  });

  // 11. process.exit(code) inside a parentPort message listener
  await new Promise((resolve, reject) => {
    const w = new Worker(`
      const { parentPort } = require('worker_threads');
      parentPort.on('message', (c) => process.exit(c));
    `, { eval: true });
    w.postMessage(19);
    w.on('error', reject);
    w.on('exit', (code) => {
      console.log('exit-from-msg:', code);
      resolve();
    });
  });
}

main().catch((e) => {
  console.error(e);
  process.exit(1);
});
