// Pattern defaults in callback parameters (`map`, `forEach`, `filter`).
const t: [string, number | undefined][] = [["a", undefined], ["b", 2]];
const mapped = t.map(([n, c = 5]) => `${n}:${c}`);
console.log("map:", mapped.join(","));

const out: string[] = [];
t.forEach(([n, c = 5]) => {
    out.push(`${n}=${c}`);
});
console.log("forEach:", out.join(","));

const kept = t.filter(([, c = 5]) => c >= 5);
console.log("filter:", kept.length);

const tn: [string, number | null][] = [["a", null], ["b", 2]];
const mappedNull = tn.map(([n, c = 5]) => `${n}:${c}`);
console.log("null:", mappedNull.join(","));

const rows: (number | undefined)[][] = [[1, undefined], [undefined, 4]];
console.log("nested:", rows.map(([a = 8, b = 9]) => a * 10 + b).join(","));

console.log("replace:", "a-b-a".replaceAll("a", (m: string, offset: number) => `${m}${offset}`));
