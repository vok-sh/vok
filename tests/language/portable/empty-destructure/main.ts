// Empty array destructuring and optional-element indexing match Node without R001 or null-to-undefined corruption.

const emptyNums: number[] = [];
const [bare] = emptyNums;
console.log("bare", bare, bare == null, undefined === bare, bare !== undefined, typeof bare, `${bare}`, String(bare));

function fLog(xs: number[]) {
    const [a] = xs;
    console.log("fLog", a);
}
fLog([]);
fLog([42]);

function fUnused(xs: number[]) {
    const [a] = xs;
    console.log("unused ok");
}
fUnused([]);

function fRet(xs: number[]): number | undefined {
    const [a] = xs;
    return a;
}
console.log("fRet", fRet([]), fRet([7]));

type Maybe = number | null;
type Either = Maybe | undefined;

const [typedSrc] = emptyNums;
const typedOpt: number | undefined = typedSrc;
console.log("typed", typedOpt);

function takeOpt(x: number | undefined) {
    console.log("takeOpt", x);
}
const [argSrc] = emptyNums;
takeOpt(argSrc);

function truthChecks(xs: number[]) {
    const [a] = xs;
    const cond = a ? "y" : "n";
    const ifRes = (() => { if (a) { return "t"; } return "f"; })();
    console.log("truth", !a, cond, ifRes, a || 9, Boolean(a));
}
truthChecks([]);
truthChecks([3]);

function chainTests(xs: number[]) {
    const [a, b] = xs;
    console.log("chain", a || b || 7, a ?? b ?? 8, Boolean(a || b));
}
chainTests([]);
chainTests([0, 4]);

const [nonNull] = [5] as number[];
console.log("bang", nonNull!);

let [mutA] = emptyNums;
console.log("letBefore", mutA);
mutA = 11;
console.log("letAfter", mutA);

let assignOpt: number | undefined = 1;
[assignOpt] = emptyNums;
console.log("assignOpt", assignOpt);

const assignObj: { x?: number } = { x: 1 };
[assignObj.x] = emptyNums;
console.log("assignObj", assignObj.x);

for (const [a, b] of [[1], [], [2, 3]]) {
    console.log("forOf", a, b);
}

const rows: number[][] = [[10], []];
rows.forEach(([a]) => console.log("each", a));

const nestedEmpty: number[][] = [[]];
const [[nestedA]] = nestedEmpty;
console.log("nested", nestedA);

const [modA] = emptyNums;
function readMod() {
    console.log("mod", modA);
}
readMod();

// Direct non-optional uses keep T (no regressions on arithmetic, i64/f64 equality, nested lambdas, shadowing).
const [x1, x2] = [1, 2];
const frac = 1.5;
console.log("nonOpt", x1 + x2, x1 === frac, x1 === 1.0);

function outerLambda(xs: number[]): number | undefined {
    const [a] = xs;
    const g = (): number => { return a; };
    return g();
}
console.log("lambda", outerLambda([10]));

function shadowCheck(xs: number[]) {
    const [a] = xs;
    const g = (a: number | undefined) => a ?? 0;
    console.log("shadow", a + 1, g(undefined));
}
shadowCheck([5]);

// Optional-element arrays: (T | undefined)[], (T | null)[], Either[], with literal and f64 subscripts.
const u0: (number | undefined)[] = [];
const [ua] = u0;
let fIdx = 0.0;
fIdx += 0.0;
console.log("u0", ua === undefined, u0[0] ?? 9, u0[fIdx] ?? 9);

const u1: (number | undefined)[] = [undefined, 4];
const [ub, uc] = u1;
console.log("u1", ub === undefined, uc, u1[0] ?? 9, u1[1] ?? 9, u1[5] ?? 9, u1[fIdx] ?? 8);

const objsU: ({ n: number } | undefined)[] = [];
console.log("objU", objsU[0]?.n, objsU[fIdx]?.n);

const n0: (number | null)[] = [];
const [na] = n0;
console.log("n0", na === null, na === undefined, na, n0[0] ?? 9, n0[fIdx] ?? 9);

const n1: (number | null)[] = [null, 5];
const [nb, nc, nd] = n1;
console.log("n1", nb === null, nb === undefined, nb, nc, nd === null, nd === undefined, n1[0] ?? 9, n1[1] ?? 9, n1[2] ?? 9);

// Option<Option<T>> flowing into Either (Maybe | undefined) binds, returns, params, and [p] = xs assignments.
const flatBind: Either = nb;
const flatBind2: Either = nd;
console.log("flatBind", flatBind === null, flatBind === undefined, flatBind2 === null, flatBind2 === undefined);

function retFlat(xs: (number | null)[]): Either {
    const [a] = xs;
    return a;
}
console.log("retFlat", retFlat([null]), retFlat([]), retFlat([6]));

function takeFlat(x: Either) {
    console.log("takeFlat", x === null, x === undefined, x);
}
takeFlat(nb);
takeFlat(nd);

let pNull: Either = 1;
[pNull] = n1;
console.log("assignNull", pNull === null, pNull === undefined);
[pNull] = n0;
console.log("assignEmpty", pNull === null, pNull === undefined);

const objsN: ({ n: number } | null)[] = [null, { n: 7 }];
console.log("objN", objsN[0]?.n, objsN[1]?.n, objsN[2]?.n);

const nu: Either[] = [null, undefined, 3];
const [nu0, nu1, nu2, nu3] = nu;
console.log("nu", nu0, nu1, nu2, nu3, nu[0] ?? 9, nu[3] ?? 9);

// Tuples preserve null vs undefined.
const tup: [number, string | null] = [1, null];
const [tx, ty] = tup;
console.log("tup", tx, ty === null, ty === undefined, ty);

// Nested destructuring of an absent-safe inner list.
const matrix: (number | null)[][] = [[null, 2], []];
const [row0] = matrix;
const [m0 = 8, m1 = 9] = row0 ?? [];
console.log("mat", m0, m1);
