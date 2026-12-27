// Computed keys in functions without a constants table, often enough to be compiled to machine code.
function alone(w) { return { [w]: w }; }
function spread(a, w) { return { ...a, [w]: 1 }; }
let sum = 0;
for (let i = 0; i < 20000; i++) { sum += spread({ n: i }, "k" + i % 3)["k" + i % 3] + alone(i % 7)[i % 7]; }
console.log(sum);
