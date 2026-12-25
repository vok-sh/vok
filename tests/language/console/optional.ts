const texts = new Map<string, string>([["t", "it's"]]);
const nums = new Map<string, number>([["t", 5]]);
console.log(texts.get("t"));
console.log(texts.get("z"), nums.get("t"), nums.get("z"));
const t = texts.get("t");
console.log(t);
console.log(t ?? "no", ["a", "b"].find((x) => x === "b"));
function pick(n: number): string | undefined { return n > 0 ? "yes's" : undefined; }
console.log(pick(1), pick(0));
interface O { s?: string; n?: number }
const o: O = { s: "it's" };
console.log(o.s, o.n, o);
