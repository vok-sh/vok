// Optional tuple items (`[string, number?]`, labeled `[a: string, b?: number]`).
const t1: [string, number?] = ["a"];
const t2: [string, number?] = ["b", 42];
const t3: [string, number?] = ["c", undefined];
console.log("t1:", t1[0], t1[1]);
console.log("t2:", t2[0], t2[1]);
console.log("t3:", t3[0], t3[1]);

const [s1, n1 = 5] = t1;
const [s2, n2 = 5] = t2;
const [s3, n3 = 5] = t3;
console.log("d:", s1, n1, s2, n2, s3, n3);

const rows: [label: string, count?: number][] = [["x"], ["y", 7], ["z", undefined]];
console.log("map:", rows.map(([k, v = 9]) => `${k}=${v}`).join(","));

const t4: [string, number?, boolean?] = ["only"];
const [a4, b4 = 1, c4 = true] = t4;
console.log("t4:", a4, b4, c4);
