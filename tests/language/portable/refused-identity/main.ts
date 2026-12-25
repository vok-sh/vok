// JavaScript finds only the very same object in a list, and Vok would find one that holds the same: refused, not another answer in silence.
type Point = { x: number };
const a: Point = { x: 1 };
const points: Point[] = [{ x: 1 }, a];
console.log(points.indexOf(a));
