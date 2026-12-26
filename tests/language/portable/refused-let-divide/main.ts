// An untyped integer let stays an integer in Vok and does not widen on `/`: refused in a TypeScript file.
let n = 5;
console.log(n / 2);
