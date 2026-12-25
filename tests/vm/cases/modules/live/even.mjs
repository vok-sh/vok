import { odd } from "./odd.mjs"; import * as counter from "./counter.mjs"; export { bump as again } from "./counter.mjs"; export * from "./odd.mjs"; export * as odds from "./odd.mjs";
export function even(n) { return n === 0 || odd(n - 1); } export function seen() { try { return counter.count; } catch (e) { return e.name; } } export const answer = even(10);
