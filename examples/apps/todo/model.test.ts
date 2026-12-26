// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0
import { expect, test } from "vitest";
import { Todo } from "./model.ts";

test("Todo schema", () => {
    expect(Todo.table).toBe("todos");
    expect(Todo.fields.map(f => f.name)).toEqual(["id", "text", "done"]);
    const id = Todo.fields.find(f => f.name === "id")!;
    const text = Todo.fields.find(f => f.name === "text")!;
    expect(id.key).toBe(true);
    expect(text.min).toBe(1);
    expect(text.max).toBe(80);
});
