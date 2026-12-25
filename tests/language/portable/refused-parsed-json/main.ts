// A value of JSON.parse with no type has no number to calculate with: the message gives the form.
const d = JSON.parse('{"n":1,"items":[]}');
console.log(d.n * 2);
