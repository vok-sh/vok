// Subclassing RegExp and Uint8Array with custom protocols and super calls.
class CountingRegExp extends RegExp {
  #calls = 0;
  constructor(pattern, flags) {
    super(pattern, flags);
  }

  exec(input) {
    this.#calls++;
    return super.exec(input);
  }

  get calls() {
    return this.#calls;
  }
}

class PacketBytes extends Uint8Array {
  static headerSize = 4;

  constructor(arg) {
    super(arg);
  }

  get version() {
    return this[0];
  }

  get kind() {
    return this[1];
  }

  get payloadLength() {
    return (this[2] << 8) | this[3];
  }

  payload() {
    return this.subarray(PacketBytes.headerSize, PacketBytes.headerSize + this.payloadLength);
  }

  checksum() {
    let sum = 0;
    for (let i = 0; i < this.length; i++) sum = (sum + this[i]) & 0xff;
    return sum;
  }
}

const re = new CountingRegExp("([a-z]+)=(\\d+)", "g");
const text = "x=10 y=25 z=7";
const pairs = [];
let m;
while ((m = re.exec(text)) !== null) {
  pairs.push(`${m[1]}:${m[2]}`);
}
console.log("matches:", pairs.join(","), "calls:", re.calls, "isRegExp:", re instanceof RegExp);

const re2 = new CountingRegExp("\\d+", "g");
const replaced = "a1b22c333".replace(re2, (s) => `[${s}]`);
console.log("replaced:", replaced, "re2 calls:", re2.calls);

const pkt = new PacketBytes([2, 9, 0, 4, 65, 66, 67, 68, 99]);
const body = pkt.payload();
console.log("pkt:", pkt instanceof Uint8Array, pkt instanceof PacketBytes, pkt.version, pkt.kind, pkt.payloadLength);
console.log("body:", body instanceof PacketBytes, body instanceof Uint8Array, Array.from(body).join(","));
console.log("checksum:", pkt.checksum(), "body checksum:", body.checksum());

const mapped = pkt.map((b) => b ^ 1);
console.log("mapped:", mapped instanceof PacketBytes, Array.from(mapped.slice(0, 4)).join(","));
