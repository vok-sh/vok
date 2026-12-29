// Nested patterns, parameter defaults with nested `{ ... } = {}`, and assignment patterns.
const xs1 = [[undefined]] as (number | undefined)[][];
const [[a1 = 8]] = xs1;
console.log("n1:", a1);

const xs2 = [[1, undefined], [undefined, 4]] as (number | undefined)[][];
for (const [x0 = 8, x1 = 9] of xs2) {
    console.log("n2:", x0, x1);
}

const xs3 = [undefined] as ((number | undefined)[] | undefined)[];
const [[a3 = 8] = []] = xs3;
console.log("n3:", a3);

const xs4 = [[null]] as (number | null)[][];
const [[a4 = 8]] = xs4;
console.log("n4:", a4);

function f({a = 1, b: {c = 2} = {}} = {}) {
    return a * 100 + c;
}
console.log("f:", f(), f({a: 10}), f({b: {c: 20}}), f({a: 10, b: {c: 20}}), f({}));

let p1: number = 0;
let p2: number = 0;
const ys = [undefined, 4] as (number | undefined)[];
[p1 = 8, p2 = 9] = ys;
console.log("a1:", p1, p2);

let a = 0;
const o = {a: 99};
({a} = o);
console.log("a2:", a);

let oa: number = 0;
let oc: number = 0;
const o2 = {b: {}} as {a?: number; b?: {c?: number}};
({a: oa = 1, b: {c: oc = 2} = {}} = o2);
console.log("a3:", oa, oc);

const o3 = {a: 10, b: {c: 20}} as {a?: number; b?: {c?: number}};
({a: oa = 1, b: {c: oc = 2} = {}} = o3);
console.log("a4:", oa, oc);

let {a: {b: mb = 2, c: [md = 3] = []} = {}, e: me = 4} = {a: {}} as {a?: {b?: number; c?: (number | undefined)[]}; e?: number};
mb += 10;
md += 20;
me += 30;
console.log("m1:", mb, md, me);

let ra: number = 0;
let rb: number = 0;
let rc: number = 0;
({a: {b: rb = 2} = {}, c: rc = 5} = {} as {a?: {b?: number}; c?: number});
console.log("a5:", rb, rc);

let ax: number = 0;
let ay: number = 0;
let az: number = 0;
const t1 = [undefined, [7]] as ((number | undefined)[] | undefined)[];
[[ax = 1] = [], [ay = 99] = []] = t1;
console.log("a6:", ax, ay);

const t2: [{a?: number} | undefined, number | undefined] = [{}, 9];
[{a: ra = 6} = {}, az = 8] = t2;
console.log("a7:", ra, az);

const o4 = {a: {b: 11}, c: 22, d: 33} as {a?: {b?: number}; c: number; d: number};
const {a: {b: rb4 = 2} = {}, ...restObj} = o4;
console.log("r1:", rb4, restObj.c, restObj.d);

const xs5: (number | undefined)[][] = [[undefined], [10], [20]];
const [[rx1 = 5], ...restArr] = xs5;
console.log("r2:", rx1, restArr.length, restArr[0][0], restArr[1][0]);
