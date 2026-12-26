const x = 4;
console.log(1 / x, 5 / 2, 1 / 2);

let harmonic = 0;
for (let i = 1; i <= 4; i++) {
    harmonic += 1 / i;
}
console.log(harmonic.toFixed(4));

const nums = [1, 2, 3, 4];
let total = 0;
for (const n of nums) {
    total += n;
}
console.log(total / nums.length);

const a: number = 7;
const b: number = 2;
console.log(a / b, Math.trunc(7 / 2), Math.floor(7 / 2));

const s = "abcdef";
console.log(s.slice(0, 5 / 2));
