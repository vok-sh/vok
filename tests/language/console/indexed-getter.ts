// Property-style getter calls on indexed Map/Set receivers work in Vok-mode TypeScript, including number subscripts.
const maps: Map<string, number>[] = [new Map([["a", 1]]), new Map([["b", 2], ["c", 3]])];
let idx: number = 1;
console.log(maps[0].size, maps[idx].size);
const sets: Set<string>[] = [new Set(["x", "y"]), new Set(["z"])];
console.log(sets[0].size, sets[idx].size);
const nested: Map<string, number>[][] = [[new Map([["k", 9]])]];
console.log(nested[0][0].size);
