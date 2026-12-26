// Signal/image processing with Uint8ClampedArray, Float32Array, TypedArray.from/of.
const W = 4;
const H = 4;
const img = new Uint8ClampedArray(W * H * 4);

// Fill deterministic gradient RGBA image
for (let y = 0; y < H; y++) {
  for (let x = 0; x < W; x++) {
    const idx = (y * W + x) * 4;
    img[idx] = x * 70 + 10;
    img[idx + 1] = y * 60 + 20;
    img[idx + 2] = (x + y) * 35;
    img[idx + 3] = 255;
  }
}

// Convert to grayscale Float32Array and back with contrast boost
const gray = new Float32Array(W * H);
for (let i = 0; i < W * H; i++) {
  const r = img[i * 4];
  const g = img[i * 4 + 1];
  const b = img[i * 4 + 2];
  gray[i] = 0.299 * r + 0.587 * g + 0.114 * b;
}

const boosted = Uint8ClampedArray.from(gray, (v) => (v - 128) * 1.6 + 128);
console.log("boosted:", boosted.join(","));

// 1D convolution with Float32Array
function convolve1D(signal, kernel) {
  const out = new Float32Array(signal.length);
  const half = Math.floor(kernel.length / 2);
  for (let i = 0; i < signal.length; i++) {
    let sum = 0;
    for (let k = 0; k < kernel.length; k++) {
      const idx = i + k - half;
      if (idx >= 0 && idx < signal.length) {
        sum += signal[idx] * kernel[k];
      }
    }
    out[i] = sum;
  }
  return out;
}

const sig = Float32Array.of(0, 1, 2, 4, 2, 1, 0);
const kern = Float32Array.of(0.25, 0.5, 0.25);
const smoothed = convolve1D(sig, kern);
console.log("smooth:", Array.from(smoothed, (v) => v.toFixed(3)).join(","));

// TypedArray.from with iterable and mapFn + thisArg
const scaleCtx = { factor: 3 };
const fromSet = Int16Array.from(new Set([5, 10, 15, 20]), function (x) {
  return x * this.factor;
}, scaleCtx);
console.log("fromSet:", fromSet.join(","));

// TypedArray.of with coercions
const ofU8 = Uint8Array.of(1, "2", true, null, 257);
console.log("ofU8:", ofU8.join(","));

// Dot product & L2 norm
const v1 = Float64Array.of(1.5, -2.5, 3.0, 4.0);
const v2 = Float64Array.of(2.0, 1.0, -1.0, 0.5);
let dot = 0;
let normSq = 0;
for (let i = 0; i < v1.length; i++) {
  dot += v1[i] * v2[i];
  normSq += v1[i] * v1[i];
}
console.log("dot:", dot.toFixed(4), "norm:", Math.sqrt(normSq).toFixed(4));
