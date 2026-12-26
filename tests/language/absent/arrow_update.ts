let a = 0;
const incPre = () => ++a;
const decPre = () => --a;
console.log(incPre(), incPre(), decPre(), a);

let b = 10;
const incPost = () => b++;
const decPost = () => b--;
console.log(incPost(), incPost(), decPost(), b);

let c = 1;
const add = (n: number) => c += n;
const mul = (n: number) => c *= n;
const set = (n: number) => c = n;
console.log(add(4), mul(3), set(7), c);

const xs = [1, 2, 3, 4];
let total = 0;
xs.forEach((x) => total += x);
console.log(total);

let idx = 0;
const preMapped = xs.map(() => ++idx);
console.log(preMapped.join(","));

let idx2 = 0;
const postMapped = xs.map(() => idx2++);
console.log(postMapped.join(","));

const box = { count: 5 };
const bumpBox = () => ++box.count;
const addBox = (d: number) => box.count += d;
console.log(bumpBox(), addBox(4), box.count);

const arr = [10, 20, 30];
let calls = 0;
function pick(): number {
    calls += 1;
    return 1;
}
const bumpArr = () => arr[pick()] += 5;
console.log(bumpArr(), arr[1], calls);
