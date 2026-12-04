// Node-side of the parity harness. Usage:
//   node tools/parity_wasm_probe.js <path-to-omega-025.wasm> <jobs.json> <out.json>
//
// jobs.json: [{ "race":0, "part":6, "body":.., "detail":.., "variant":0 }, ...]
// out.json : same order, each -> { rc, dims:[w,d,h], rgb:<base64 raw half-range>, } or { rc, fault }
// Also dumps cgen.js outputs for "procedural" species as raw half-range grids keyed by species.
const fs = require("fs");
const path = require("path");

async function main() {
  const [wasmPath, jobsPath, outPath, cgenOutPath] = process.argv.slice(2);
  const bytes = fs.readFileSync(wasmPath);
  const { instance } = await WebAssembly.instantiate(bytes, {});
  const exp = instance.exports;
  const mem = exp.memory;
  const out = [];
  const jobs = JSON.parse(fs.readFileSync(jobsPath, "utf8"));
  for (const j of jobs) {
    const rc = exp.paint_part(j.race >>> 0, j.part >>> 0, j.body >>> 0, j.detail >>> 0, j.variant >>> 0);
    if (rc !== 0) { out.push({ rc }); continue; }
    const hdr = new Uint32Array(mem.buffer, exp.get_header_ptr(), 4);
    const raw = new Uint8Array(mem.buffer, exp.get_rgb_ptr(), hdr[3]);
    out.push({ rc: 0, dims: [hdr[0], hdr[1], hdr[2]], rgb: Buffer.from(raw).toString("base64") });
  }
  fs.writeFileSync(outPath, JSON.stringify(out));
  if (cgenOutPath) {
    // cgen.js expects `window`
    global.window = global;
    require(path.resolve(__dirname, "..", "web", "js", "cgen.js"));
    const C = global.CwoCgen;
    const cgenOut = [];
    const speciesList = JSON.parse(fs.readFileSync(path.resolve(__dirname, "..", "web", "sprites", "creature-sprites.json"), "utf8"));
    const cgenJobs = JSON.parse(fs.readFileSync(cgenOutPath + ".jobs.json", "utf8"));
    for (const j of cgenJobs) {
      const sp = speciesList[String(j.race)];
      const parts = C.generateProceduralCreature(sp, j.body, j.detail, null);
      cgenOut.push({ race: j.race, body: j.body, detail: j.detail, parts });
    }
    fs.writeFileSync(cgenOutPath, JSON.stringify(cgenOut));
  }
}
main().catch(e => { console.error("FATAL", e); process.exit(1); });
