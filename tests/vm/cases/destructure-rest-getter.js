const log = [];
const src = {
  get a() { log.push("a"); return 1; },
  get b() { log.push("b"); return 2; },
  get c() { log.push("c"); return 3; },
};
const k = "b";
const { a, [k]: bv, ...rest } = src;
console.log(a, bv, JSON.stringify(rest));
console.log(log.join(","));
