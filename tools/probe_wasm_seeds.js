// Probe omega-025.wasm's paint_part directly across many seeds, bypassing all
// JS glue layers (app.js/cgen.js), to find exactly where the REAL emulated
// program's output breaks (or doesn't) for non-default seeds.
const fs = require("fs");
const path = require("path");

async function main() {
  const wasmPath = path.resolve(__dirname, "..", "..", "cwo-cgen", "web", "wasm", "omega-025.wasm");
  const bytes = fs.readFileSync(wasmPath);
  const { instance } = await WebAssembly.instantiate(bytes, {});
  const exp = instance.exports;
  console.log("exports:", Object.keys(exp).join(", "));
  const mem = exp.memory;
  const paint_part = exp.paint_part;
  const has_part = exp.has_part;
  const get_header_ptr = exp.get_header_ptr;
  const get_rgb_ptr = exp.get_rgb_ptr;

  const seeds = [
    [0x62B3F1E4, 0x111C2121], // default
    [0, 0],
    [1, 1],
    [0x12345678, 0xCAFEBABE],
    [0xDEADBEEF, 0x1000],
    [0x7fffffff, 0x7fffffff],
    [0xffffffff, 0xffffffff],
  ];
  for (let race = 0; race <= 3; race++) { // elf/elf-f/human/human-f
    console.log("== race", race, "==");
    for (const [body, detail] of seeds) {
      const rows = [];
      for (let part = 0; part < 12; part++) {
        if (has_part && !has_part(race >>> 0, part >>> 0)) continue;
        const rc = paint_part(race >>> 0, part >>> 0, body >>> 0, detail >>> 0, 0 >>> 0);
        let dims = null, rgbLen = 0, nonzero = 0;
        if (rc === 0 && get_header_ptr) {
          const hp = get_header_ptr() >>> 0;
          const u32 = new Uint32Array(mem.buffer, hp, 4);
          dims = [u32[0], u32[1], u32[2]];
          rgbLen = u32[3];
          if (get_rgb_ptr && rgbLen > 0) {
            const rp = get_rgb_ptr() >>> 0;
            const u8 = new Uint8Array(mem.buffer, rp, Math.min(rgbLen, 300000));
            for (let i = 0; i < u8.length; i++) if (u8[i] !== 0) nonzero++;
          }
        }
        rows.push(`part${part}:rc=${rc}${dims ? ` dims=${dims.join("x")} rgbLen=${rgbLen} nz=${nonzero}` : ""}`);
      }
      console.log(`  body=0x${body.toString(16)} detail=0x${detail.toString(16)} -> ${rows.join(" | ")}`);
    }
  }
}
main().catch(e => { console.error("FATAL", e); process.exit(1); });
