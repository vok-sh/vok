for (const src of ["this++;", "function f(){ new.target++; }", "a?.b++;"]) {
  let caught = "";
  try { eval(src); } catch (e) { caught = e.name; }
  console.log(caught);
}
