// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// A class of another module: its constructor, its static methods and its async methods.
import { Shape, Tab } from "./shapes.ts";

const shape = new Shape("box");
console.log(shape.name, shape.width);
console.log(Shape.digest("a"), Shape.counted("ab"));
console.log(await shape.side(2), await shape.sides2(3), await shape.sides2(-1), (await Shape.made("cone")).name);
const tab = new Tab((text: string) => `<${text}>`);
console.log(tab.send("a"), tab.said("b"), tab.next === undefined);

class Cursor {
    pos = 0;
    text = "123x";
}
function advance(alias: Cursor): boolean {
    alias.pos += 1;
    return true;
}
const cursor = new Cursor();
while (cursor.pos < cursor.text.length && cursor.text.charCodeAt(cursor.pos) <= 57) {
    if (cursor.pos === 1 && advance(cursor)) { console.log(cursor.pos); }
    cursor.pos += 1;
}
console.log(cursor.pos, cursor.text.charAt(cursor.pos));
