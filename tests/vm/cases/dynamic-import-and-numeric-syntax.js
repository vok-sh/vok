function syntaxError(code) {
    try {
        new Function(code);
        return false;
    } catch (e) {
        return e instanceof SyntaxError;
    }
}

// Dynamic import() / import.meta / import.source / import.defer syntax validation
console.log("new import:", syntaxError("new import('./a.js')"));
console.log("new import.source:", syntaxError("new import.source('./a.js')"));
console.log("new import.defer:", syntaxError("new import.defer('./a.js')"));
console.log("typeof import:", syntaxError("typeof import"));
console.log("typeof import.source:", syntaxError("typeof import.source"));
console.log("typeof import.defer:", syntaxError("typeof import.defer"));
console.log("import.unknown:", syntaxError("import.UNKNOWN('./a.js')"));
console.log("import empty:", syntaxError("import()"));
console.log("import spread:", syntaxError("import(...['./a.js'])"));
console.log("import 3 args:", syntaxError("import('a', {}, 3)"));
console.log("import optional:", syntaxError("import?.('./a.js')"));
console.log("valid import 1:", !syntaxError("import('./a.js')"));
console.log("valid import trailing:", !syntaxError("import('./a.js',)"));
console.log("valid import 2 trailing:", !syntaxError("import('./a.js', { with: { type: 'json' } },)"));
console.log("valid import.source:", !syntaxError("import.source('./a.js')"));
console.log("valid import.defer:", !syntaxError("import.defer('./a.js')"));
console.log("valid new (import):", !syntaxError("new (import('./a.js'))"));

// Numeric and BigInt literal syntax validation
console.log("3in:", syntaxError("3in []"));
console.log("0x:", syntaxError("0x"));
console.log("0b2:", syntaxError("0b2"));
console.log("0o8:", syntaxError("0o8"));
console.log("01n:", syntaxError("01n"));
console.log("08n:", syntaxError("08n"));
console.log("1.5n:", syntaxError("1.5n"));
console.log("1e2n:", syntaxError("1e2n"));
console.log("0_0:", syntaxError("0_0"));
console.log("01_2:", syntaxError("01_2"));
console.log("08_9:", syntaxError("08_9"));
console.log("1__2:", syntaxError("1__2"));
console.log("1_:", syntaxError("1_"));
console.log("1._2:", syntaxError("1._2"));
console.log("1_.2:", syntaxError("1_.2"));
console.log("1_n:", syntaxError("1_n"));
console.log("0x_1:", syntaxError("0x_1"));
console.log("08e+:", syntaxError("08e+"));
console.log("08e-:", syntaxError("08e-"));
console.log("09e:", syntaxError("09e"));
console.log("valid 08e1:", !syntaxError("08e1"));
console.log("valid nums:", 1_000, 0xff_ff, 0b10_10, 0o7_7, 1_000n, 0x1_0n);
