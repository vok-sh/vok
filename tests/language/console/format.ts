class S { x = 3; toString(): string { return `S(${this.x})`; } }
interface R { a: number; b: { c: number[] } }
const s = new S(); const r: R = { a: 1, b: { c: [1, 2] } };
const maybe = new Map<string, R>([["r", r]]);
const texts = new Map<string, string>([["t", "it's"]]);
const list: S[] = [s];
console.log(s, list, `${s}`, "x" + `${s}`);
console.log("%s is %d", "a", 5);
console.log("%s %s %s", s, r, list);
console.log("%s|%s|%s|%s", true, undefined, 1.5, "it's", "more", r, 7);
console.log("%d %d %d %d", "42", 1.5, true, "x");
console.log("%i %i %i %f %f", 42.9, "17px", -0.5, "1.25abc", 3);
console.log("%j %j", r, "q\"x");
console.log("%o %O", "text", r);
console.log("%c styled", "color: red", "x");
console.log("100%", 5, "50%% off");
console.log("%% %s %x %", "a");
console.log("%s only", );
console.log("%s");
console.log("%%");
console.log("%s %s", "one");
console.log("percent %d%% done", 40);
console.log("줄\t%s\n끝", "가");
console.error("%s", "err");
console.log(maybe.get("r"), maybe.get("z"), texts.get("t"), texts.get("z"));
console.log(maybe.get("z") ?? r, r.a > 0 ? r : { a: 2, b: { c: [] } });
console.log(undefined, 1);
const o: { v?: S; w: S | undefined } = { w: undefined };
console.log(o, o.v, o.w);
