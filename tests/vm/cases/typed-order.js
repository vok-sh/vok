// The comparison of a typed array gives a number.
try { console.log(BigInt64Array.of(3n, 1n, 2n).sort((a, b) => b - a)); } catch (e) { console.log(e.name); } console.log(BigInt64Array.of(3n, 1n, 2n).sort((a, b) => Number(b - a)), Int8Array.of(3, 1, 2).sort((a, b) => String(a - b)));
