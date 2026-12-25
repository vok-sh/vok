import { even } from "./even.mjs"; export function odd(n) { return n !== 0 && even(n - 1); } export let state = "odd"; export const early = even(4); state += "!";
