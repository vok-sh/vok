const order = [];
const fs = require('fs');
fs.readFile(__filename, () => {
  setTimeout(() => order.push('to'), 0);
  setImmediate(() => {
    order.push('imm');
    setTimeout(() => console.log(order.join(',')), 10);
  });
});
