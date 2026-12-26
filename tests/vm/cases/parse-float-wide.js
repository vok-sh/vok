// parseFloat of whole numbers around 2^47, where an integer of the engine ends, and up to the 15 digits of its short way.
for (const t of ["140737488355327", "140737488355328", "-140737488355328", "-140737488355329", "745148748159408", "-314460580596736", "999999999999999", "+999999999999999px", "9007199254740993", "-0", "140737488355328.5"]) {
    console.log(t, parseFloat(t), Object.is(parseFloat(t), Number(t.replace("px", ""))));
}
