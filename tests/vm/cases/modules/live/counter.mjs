import { seen } from "./even.mjs";
export let count = 0; export function bump() { count++; return count; } export { count as "the count" }; export default function () { return "unnamed " + count; }
export const early = seen();
