// console.log and %o/%O/%s preserve null vs undefined inside containers, tuples, maps, records, classes, and generics.
const xs: (string | null)[] = ["a", null];
const ys: (string | undefined)[] = ["b", undefined];
type MaybeStr = string | null;
const zs: (MaybeStr | undefined)[] = ["c", null, undefined];
console.log(xs);
console.log(ys);
console.log(zs);
console.log([null as string | null]);
console.log([[1, null as number | null]]);

const grid: (number | null)[][] = [[1, null], [null, 2]];
console.log(grid);
console.log(grid[0]);
console.log(grid.at(0), grid.at(99));
console.log(xs.at(0)!, xs.at(1), xs.at(99), ys.at(0)!);
for (const row of grid) { console.log(row); }

type OptNullList = (string | null)[] | null;
type Holder = {
    xs: (string | null)[];
    ys: (string | undefined)[];
    opt: (string | null)[] | null;
    optUndef?: (string | null)[];
    optBoth?: (string | null)[] | null;
    reqBoth: OptNullList | undefined;
};
const h1: Holder = { xs: ["a", null], ys: ["b", undefined], opt: [null, "c"], optUndef: [null], optBoth: null, reqBoth: undefined };
const h2: Holder = { xs: [null], ys: [undefined], opt: null, optBoth: [null, "d"], reqBoth: [null] };
console.log(h1);
console.log(h2);
if (h1.opt !== null) { console.log(h1.opt); }
if (h2.optBoth !== undefined) { console.log(h2.optBoth); }

const tup3: [number, string | null, string | undefined] = [1, null, undefined];
const tupList: [number, string | null][] = [[1, null], [2, "ok"]];
const tupMix: [string | null, (string | null)[]] = [null, ["a", null]];
const tupSplit: [(string | null)[], (string | undefined)[]] = [[null], [undefined]];
const tupNested: [[number, string | null], number] = [[1, null], 2];
const tupOptList: [number, (number | null)[] | null] = [1, [2, null]];
console.log(tup3);
console.log(tupList);
console.log(tupMix);
console.log(tupSplit);
console.log(tupNested);
console.log(tupOptList);

const m1 = new Map<string, string | null>([["a", null], ["b", "ok"]]);
const m2 = new Map<string, (string | null)[]>([["a", ["x", null]]]);
const r1: Record<string, string | null> = { a: null, b: "ok" };
const r2: Record<string, (string | null)[]> = { a: ["x", null] };
const s1 = new Set<string | null>(["a", null]);
console.log(m1);
console.log(m2);
console.log(r1);
console.log(r2);
console.log(s1);

class C { xs: (string | null)[] = [null, "k"]; }
console.log(new C());
type Inner = { ys: (string | undefined)[] };
const noLeak: (Inner | null)[] = [{ ys: ["a", undefined] }, null];
console.log(noLeak);

type Rows<T> = (T | null)[];
const genericAlias: Rows<string> = ["g", null];
console.log(genericAlias);

type Box<T> = { xs: T };
const boxNull: Box<(string | null)[]> = { xs: ["a", null] };
const boxUndef: Box<(string | undefined)[]> = { xs: ["a", undefined] };
console.log(boxNull);
console.log(boxUndef);
console.log(boxNull.xs);
console.log(boxUndef.xs);

type Wrap<T> = { a: (T | null)[]; b: T };
const wrapNull: Wrap<(string | null)[]> = { a: [["x", null], null], b: [null, "y"] };
const wrapUndef: Wrap<(string | undefined)[]> = { a: [["x", undefined], null], b: [undefined, "y"] };
console.log(wrapNull);
console.log(wrapUndef);

class GBox<T> { xs: T; constructor(xs: T) { this.xs = xs; } }
console.log(new GBox<(string | null)[]>([null, "g"]));
console.log(new GBox<(string | undefined)[]>([undefined, "g"]));
console.log(new Map([["a", null as string | null]]));
console.log(new Set([null as string | null]));

console.log({ xs: [null as string | null] });
console.log({ xs: [undefined as string | undefined] });

console.log("%o %O %O %O", r1, xs, tupSplit, boxNull);
console.log("%s %s %s %s", h1.opt, h2.opt, h1.optBoth, h2.optBoth);
console.log(h2.opt ?? [null as string | null]);
console.log(h1.opt ?? []);
const pick = false;
console.log(pick ? [null as string | null] : [undefined as string | undefined]);
console.log(h2.opt ?? [undefined as string | undefined]);
console.log([pick ? xs : null, !pick ? xs : null]);
