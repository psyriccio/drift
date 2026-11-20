// Generates the placeholder DRIFT Controller icon set.
//
// The repository has no artwork. This script draws a deliberate dark tile with
// a five-bar waveform: teal outer bars and an amber centre bar. Every icon is
// rendered from the same vector description at 4x4 supersampling, so the PNG
// sizes and the Windows ICO stay visually consistent.
//
// Run with `npm run icons`. Output goes to src-tauri/icons/.
import { mkdir, writeFile } from "node:fs/promises";
import path from "node:path";
import zlib from "node:zlib";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "..");
const outputDir = path.join(root, "src-tauri", "icons");

const BRIGHT = { r: 0x6f, g: 0xef, b: 0xdb };
const AMBER = { r: 0xf5, g: 0xa6, b: 0x48 };
const BG_TOP = { r: 0x11, g: 0x1d, b: 0x29 };
const BG_BOTTOM = { r: 0x05, g: 0x08, b: 0x0c };
const BORDER = { r: 0x2c, g: 0x4b, b: 0x59 };

// Five waveform bars, normalised to the icon edge. The centre bar is tallest.
const BARS = [
  { height: 0.30, colour: BRIGHT },
  { height: 0.58, colour: BRIGHT },
  { height: 0.88, colour: AMBER },
  { height: 0.58, colour: BRIGHT },
  { height: 0.30, colour: BRIGHT },
];
const BAR_WIDTH = 0.095;
const BAR_GAP = 0.050;
const BAR_STRIDE = BAR_WIDTH + BAR_GAP;
const BARS_WIDTH = BARS.length * BAR_WIDTH + (BARS.length - 1) * BAR_GAP;

function roundedPanel(u, v) {
  const half = 0.455;
  const radius = 0.155;
  const qx = Math.abs(u - 0.5) - (half - radius);
  const qy = Math.abs(v - 0.5) - (half - radius);
  const outside = Math.hypot(Math.max(qx, 0), Math.max(qy, 0));
  const inside = Math.min(Math.max(qx, qy), 0);
  return outside + inside - radius;
}

function barDistance(u, v, centreX, height) {
  const halfHeight = height / 2;
  const qx = Math.abs(u - centreX) - 0;
  const qy = Math.abs(v - 0.5) - (halfHeight - BAR_WIDTH / 2);
  return (
    Math.hypot(Math.max(qx, 0), Math.max(qy, 0)) +
    Math.min(Math.max(qx, qy), 0) -
    BAR_WIDTH / 2
  );
}

function lerp(a, b, t) {
  return {
    r: a.r + (b.r - a.r) * t,
    g: a.g + (b.g - a.g) * t,
    b: a.b + (b.b - a.b) * t,
  };
}

function sample(u, v) {
  const panel = roundedPanel(u, v);
  if (panel > 0) {
    return { r: 0, g: 0, b: 0, a: 0 };
  }
  let colour = lerp(BG_TOP, BG_BOTTOM, Math.min(1, Math.max(0, (v - 0.08) / 0.84)));
  if (panel > -0.014) {
    colour = lerp(colour, BORDER, 0.8);
  }

  const left = 0.5 - BARS_WIDTH / 2;
  for (let index = 0; index < BARS.length; index += 1) {
    const centreX = left + BAR_WIDTH / 2 + index * BAR_STRIDE;
    if (barDistance(u, v, centreX, BARS[index].height) <= 0) {
      colour = BARS[index].colour;
      break;
    }
  }
  return { ...colour, a: 1 };
}

function render(size) {
  const samples = 4;
  const pixels = Buffer.alloc(size * size * 4);
  for (let y = 0; y < size; y += 1) {
    for (let x = 0; x < size; x += 1) {
      let r = 0;
      let g = 0;
      let b = 0;
      let a = 0;
      for (let sy = 0; sy < samples; sy += 1) {
        for (let sx = 0; sx < samples; sx += 1) {
          const sampleColour = sample(
            (x + (sx + 0.5) / samples) / size,
            (y + (sy + 0.5) / samples) / size,
          );
          r += sampleColour.r;
          g += sampleColour.g;
          b += sampleColour.b;
          a += sampleColour.a;
        }
      }
      const count = samples * samples;
      const offset = (y * size + x) * 4;
      pixels[offset] = Math.round(r / count);
      pixels[offset + 1] = Math.round(g / count);
      pixels[offset + 2] = Math.round(b / count);
      pixels[offset + 3] = Math.round((a / count) * 255);
    }
  }
  return pixels;
}

const CRC_TABLE = (() => {
  const table = new Uint32Array(256);
  for (let n = 0; n < 256; n += 1) {
    let value = n;
    for (let bit = 0; bit < 8; bit += 1) {
      value = value & 1 ? 0xedb88320 ^ (value >>> 1) : value >>> 1;
    }
    table[n] = value >>> 0;
  }
  return table;
})();

function crc32(buffer) {
  let crc = 0xffffffff;
  for (const byte of buffer) {
    crc = CRC_TABLE[(crc ^ byte) & 0xff] ^ (crc >>> 8);
  }
  return (crc ^ 0xffffffff) >>> 0;
}

function pngChunk(type, data) {
  const typeBytes = Buffer.from(type, "ascii");
  const body = Buffer.concat([typeBytes, data]);
  const length = Buffer.alloc(4);
  length.writeUInt32BE(data.length, 0);
  const checksum = Buffer.alloc(4);
  checksum.writeUInt32BE(crc32(body), 0);
  return Buffer.concat([length, body, checksum]);
}

function encodePng(size, pixels) {
  const header = Buffer.alloc(13);
  header.writeUInt32BE(size, 0);
  header.writeUInt32BE(size, 4);
  header[8] = 8; // bit depth
  header[9] = 6; // RGBA
  header[10] = 0;
  header[11] = 0;
  header[12] = 0;

  const stride = size * 4;
  const raw = Buffer.alloc((stride + 1) * size);
  for (let y = 0; y < size; y += 1) {
    raw[y * (stride + 1)] = 0;
    pixels.copy(raw, y * (stride + 1) + 1, y * stride, (y + 1) * stride);
  }

  return Buffer.concat([
    Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]),
    pngChunk("IHDR", header),
    pngChunk("IDAT", zlib.deflateSync(raw, { level: 9 })),
    pngChunk("IEND", Buffer.alloc(0)),
  ]);
}

function encodeBmpEntry(size, pixels) {
  const xorSize = size * size * 4;
  const andStride = Math.ceil(size / 32) * 4;
  const andSize = andStride * size;
  const header = Buffer.alloc(40);
  header.writeUInt32LE(40, 0);
  header.writeInt32LE(size, 4);
  header.writeInt32LE(size * 2, 8);
  header.writeUInt16LE(1, 12);
  header.writeUInt16LE(32, 14);
  header.writeUInt32LE(0, 16);
  header.writeUInt32LE(xorSize + andSize, 20);
  header.writeInt32LE(0, 24);
  header.writeInt32LE(0, 28);
  header.writeUInt32LE(0, 32);
  header.writeUInt32LE(0, 36);

  const xor = Buffer.alloc(xorSize);
  const and = Buffer.alloc(andSize);
  for (let y = 0; y < size; y += 1) {
    for (let x = 0; x < size; x += 1) {
      const source = (y * size + x) * 4;
      const target = ((size - 1 - y) * size + x) * 4;
      xor[target] = pixels[source + 2];
      xor[target + 1] = pixels[source + 1];
      xor[target + 2] = pixels[source];
      xor[target + 3] = pixels[source + 3];
      if (pixels[source + 3] < 128) {
        const maskOffset = (size - 1 - y) * andStride + (x >> 3);
        and[maskOffset] |= 0x80 >> (x & 7);
      }
    }
  }
  return Buffer.concat([header, xor, and]);
}

function encodeIco(entries) {
  const header = Buffer.alloc(6);
  header.writeUInt16LE(0, 0);
  header.writeUInt16LE(1, 2);
  header.writeUInt16LE(entries.length, 4);

  const directory = Buffer.alloc(entries.length * 16);
  let offset = header.length + directory.length;
  entries.forEach((entry, index) => {
    const at = index * 16;
    directory[at] = entry.size >= 256 ? 0 : entry.size;
    directory[at + 1] = entry.size >= 256 ? 0 : entry.size;
    directory[at + 2] = 0;
    directory[at + 3] = 0;
    directory.writeUInt16LE(1, at + 4);
    directory.writeUInt16LE(32, at + 6);
    directory.writeUInt32LE(entry.data.length, at + 8);
    directory.writeUInt32LE(offset, at + 12);
    offset += entry.data.length;
  });

  return Buffer.concat([header, directory, ...entries.map((entry) => entry.data)]);
}

await mkdir(outputDir, { recursive: true });

const pngSizes = [
  { file: "32x32.png", size: 32 },
  { file: "128x128.png", size: 128 },
  { file: "128x128@2x.png", size: 256 },
  { file: "icon.png", size: 512 },
];

for (const { file, size } of pngSizes) {
  await writeFile(path.join(outputDir, file), encodePng(size, render(size)));
}

const icoSizes = [16, 24, 32, 48, 64, 128, 256];
const icoEntries = icoSizes.map((size) => {
  const pixels = render(size);
  return {
    size,
    data: size >= 256 ? encodePng(size, pixels) : encodeBmpEntry(size, pixels),
  };
});
await writeFile(path.join(outputDir, "icon.ico"), encodeIco(icoEntries));

console.log(
  `wrote ${pngSizes.length} PNG icons and icon.ico (${icoSizes.join(", ")} px) to src-tauri/icons`,
);
