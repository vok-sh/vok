// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

class Cursor {
    text: string;
    pos: number = 0;
    constructor(text: string) { this.text = text; }
    sum(): number {
        let n = 0;
        let total = 0;
        while (this.pos < this.text.length) {
            const c = this.text.charCodeAt(this.pos);
            this.pos += 1;
            if (c === 44) { total += n; n = 0; }
            else { n = n * 10 + c - 48; }
        }
        return total + n;
    }
}

const cursor = new Cursor(process.argv[2]);
const count = Number(process.argv[3]);
let checksum = 0;
for (let i = 0; i < count; i += 1) {
    cursor.pos = i % 2;
    checksum += cursor.sum();
}
console.log(checksum);
