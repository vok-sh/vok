// ES modules share their names: a name read late has its present value, cycles work, and a module that awaits holds back only those that need it.
import named, { count, bump, "the count" as quoted, early } from "./modules/live/counter.mjs"; import * as all from "./modules/live/counter.mjs"; import { even, answer, again, odds, state } from "./modules/live/even.mjs"; import plain, * as plainAll from "./modules/live/plain-order.mjs";
import require from "./modules/live/require.cjs";
console.log(count, bump(), count, quoted, all.count, again(), count, named(), named.name, early, even(7), answer, state, odds.early);
console.log(Object.keys(all), Object.prototype.toString.call(all), Object.getOwnPropertyDescriptor(all, "count"), "zz" in all, all.zz, Object.isFrozen(all), Object.isSealed(all), Object.getPrototypeOf(all));
for (const f of [() => { count = 5; }, () => { all.count = 5; }, () => { all.zz = 5; }, () => { delete all.count; }]) { try { f(); console.log("no error"); } catch (e) { console.log(e.name); } }
globalThis.order = []; for (const m of ["missing", "missing2", "after-throw", "after-throw", "both"]) { try { const v = await import(`./modules/live/${m}.mjs`); order.push(Object.keys(v).join()); } catch (e) { order.push(e.name); } }
console.log(order.join(", "), plain, Object.keys(plainAll).length);
const cjs = await import("./modules/live/plain.cjs"); cjs.default.set(9); console.log(cjs.a, cjs.default.a, Object.keys(cjs));
const later = import("./modules/live/free.mjs").then((v) => v.b); order.length = 0; order.push("first"); console.log(await later, order.join());
console.log(require("./odd.mjs").state, require("./odd.mjs") === odds); try { require("./slow-again.mjs"); } catch (e) { console.log(e.code); }
