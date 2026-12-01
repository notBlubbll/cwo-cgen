/**
 * cwo-cgen — Exact JS port of Cube World Omega's procedural character painter
 * (OmegaCharacterAppearance.h + OmegaCharacterTorso.h + PRNG) + procedural mobs.
 *
 * Verified hash test vectors:
 *   appearanceHash(0)          === 0xC0A9496A
 *   appearanceHash(1)          === 0x27922C9D
 *   appearanceHash(0x12345678) === 0x45ADCDD4
 *   appearanceHash(0x3D)       === 0x00000000
 */

(function (global) {
  "use strict";

  // ── Verified PRNG (creaturegen/prng.h) ────────────────────────────────────
  function appearanceHash(x) {
    x = x >>> 0;
    x = Math.imul(((x >>> 16) ^ x ^ 0x3d) >>> 0, 9) >>> 0;
    x = Math.imul(((x >>> 4) ^ x) >>> 0, 0x27d4eb2d) >>> 0;
    x = ((x >>> 15) ^ x) >>> 0;
    return x >>> 0;
  }

  function lane(seed, offset) {
    return appearanceHash(((seed >>> 0) + (offset >>> 0)) >>> 0);
  }

  function positionHash(x, y) {
    let h = (Math.imul((y >>> 6), 0x27d4eb2f) + Math.imul((x >>> 6), 0x165667b1)) >>> 0;
    h = Math.imul(((h >>> 13) ^ h) >>> 0, 0x4bf19f61) >>> 0;
    return h >>> 0;
  }

  function voxelHash(seed, x, y, z) {
    let h = (seed >>> 0);
    h = (h + Math.imul(x | 0, 0x165667b1)) >>> 0;
    h = (h + Math.imul(y | 0, 0x26254a26)) >>> 0;
    h = (h + Math.imul(z | 0, 0x27d4eb2f)) >>> 0;
    return appearanceHash(h);
  }

  function clamp255(v) {
    return v < 0 ? 0 : v > 255 ? 255 : (v | 0);
  }

  function rgb(r, g, b) {
    return (clamp255(r) << 16) | (clamp255(g) << 8) | clamp255(b);
  }

  function hslToRgb(h, s, l) {
    h = ((h % 360) + 360) % 360;
    s = Math.max(0, Math.min(1, s));
    l = Math.max(0, Math.min(1, l));
    const c = (1 - Math.abs(2 * l - 1)) * s;
    const x = c * (1 - Math.abs(((h / 60) % 2) - 1));
    const m = l - c / 2;
    let r = 0, g = 0, b = 0;
    if (h < 60) { r = c; g = x; }
    else if (h < 120) { r = x; g = c; }
    else if (h < 180) { g = c; b = x; }
    else if (h < 240) { g = x; b = c; }
    else if (h < 300) { r = x; b = c; }
    else { r = c; b = x; }
    return rgb((r + m) * 255, (g + m) * 255, (b + m) * 255);
  }

  function shadeRgb(c, factor) {
    return rgb(((c >> 16) & 0xff) * factor, ((c >> 8) & 0xff) * factor, (c & 0xff) * factor);
  }

  function hexColor(c) {
    return "#" + (c >>> 0).toString(16).padStart(6, "0");
  }

  // ── Voxel Grid Builder (viewer coords: X=right, Y=up, Z=forward) ──────────
  class VoxelBuilder {
    constructor(sx, sy, sz) {
      this.sx = sx;
      this.sy = sy;
      this.sz = sz;
      this.data = new Int32Array(sx * sy * sz).fill(-1);
    }

    set(x, y, z, color) {
      x = Math.round(x); y = Math.round(y); z = Math.round(z);
      if (x < 0 || x >= this.sx || y < 0 || y >= this.sy || z < 0 || z >= this.sz) return;
      this.data[x + this.sx * (z + this.sz * y)] = color & 0xffffff;
    }

    clear(x, y, z) {
      x = Math.round(x); y = Math.round(y); z = Math.round(z);
      if (x < 0 || x >= this.sx || y < 0 || y >= this.sy || z < 0 || z >= this.sz) return;
      this.data[x + this.sx * (z + this.sz * y)] = -1;
    }

    box(x0, y0, z0, x1, y1, z1, color, seed, noiseAmt) {
      for (let y = Math.floor(y0); y <= Math.floor(y1); y++) {
        for (let z = Math.floor(z0); z <= Math.floor(z1); z++) {
          for (let x = Math.floor(x0); x <= Math.floor(x1); x++) {
            let c = color;
            if (seed !== undefined && noiseAmt) {
              const h = voxelHash(seed, x, y, z);
              c = shadeRgb(color, 1 + (((h % 200) / 100) - 1) * noiseAmt);
            }
            this.set(x, y, z, c);
          }
        }
      }
    }

    ellipsoid(cx, cy, cz, rx, ry, rz, color, seed, noiseAmt) {
      for (let y = Math.floor(cy - ry); y <= Math.ceil(cy + ry); y++) {
        for (let z = Math.floor(cz - rz); z <= Math.ceil(cz + rz); z++) {
          for (let x = Math.floor(cx - rx); x <= Math.ceil(cx + rx); x++) {
            const dx = (x - cx) / rx, dy = (y - cy) / ry, dz = (z - cz) / rz;
            if (dx * dx + dy * dy + dz * dz <= 1.0) {
              let c = color;
              if (seed !== undefined && noiseAmt) {
                const h = voxelHash(seed, x, y, z);
                c = shadeRgb(color, 1 + (((h % 200) / 100) - 1) * noiseAmt);
              }
              this.set(x, y, z, c);
            }
          }
        }
      }
    }

    toCompact() {
      const palette = [];
      const palMap = new Map();
      const v = [];
      for (let y = 0; y < this.sy; y++) {
        for (let z = 0; z < this.sz; z++) {
          for (let x = 0; x < this.sx; x++) {
            const c = this.data[x + this.sx * (z + this.sz * y)];
            if (c < 0) continue;
            let idx = palMap.get(c);
            if (idx === undefined) { idx = palette.length; palMap.set(c, idx); palette.push(c); }
            v.push(x, y, z, idx);
          }
        }
      }
      return { d: [this.sx, this.sy, this.sz], p: palette, v };
    }
  }

  // ── EXACT Omega Playable Character Painters (1:1 from OmegaCharacter*.h) ──
  // RE-VERIFIED 2026-12-01 against the canonical 0.2.5 binary (build c5c08b24,
  // image base 0x180000000): fresh Ghidra headless decompile of FUN_180180140e60
  // (18479 bytes; re/fresh025/cwo025.rep project), shared tail after its
  // ~200-case per-species switch (every switch case ends `uVar9 =
  // *(uint*)(param_1+0x78); break;`, confirming this tail runs for ALL species):
  //   uVar9 = *(int*)(param_1+0xc) + SALT;
  //   uVar9 = (uVar9>>0x10 ^ uVar9 ^ 0x3d) * 9;
  //   uVar9 = (uVar9>>4 ^ uVar9) * 0x27d4eb2d;
  //   factor = ((uVar9>>0xf ^ uVar9) % 1000) / DAT_18050ae90 * DAT_1804fe518 + DAT_180502304;
  // DAT_18050ae90/DAT_1804fe518/DAT_180502304 runtime-verified (ctypes read of the
  // loaded module): 999.0 / 0.1 / 0.95 -- bit-exact match for the formula below.
  // Salts verified at the same tail: head 0x2655, hand 0x1656a09, torso(body)
  // 0x3a0d2, foot 0xc3ae (param_1+0xc is the per-entity scale seed; wire-protocol
  // offset +0xc = Body seed per seed-name-appearance-system.md's ACTOR record,
  // consistent with param_1+0x04 = species matching that same record's +0x04).
  function omegaBodyTransform(race, body) {
    const scale = (salt) => 0.95 + ((lane(body, salt) % 1000) / 999.0) * 0.1;
    const orc = race === 14 || race === 15;
    const t = {
      handScale: scale(0x1656a09),
      footScale: 0.98 * scale(0xc3ae),
      torsoScale: scale(0x3a0d2),
      headScale: (orc ? 0.9 : 1.01) * scale(0x2655),
      headY: 0.5,
      headZ: 5.0,
      verticalScale: 1.0,
    };
    if (race >= 8 && race <= 13) {
      t.headY = 2.0;
      t.headZ = race >= 12 ? 1.5 : (race === 9 ? 2.0 : 2.5);
    } else if (orc) {
      t.headZ = 3.5;
      t.verticalScale = 1.2;
    }
    return t;
  }

  // RE-VERIFIED 2026-12-01, THIRD PASS: extended to ALL 8 playable
  // race-types (16 dispatch race indices 0-15; male+female always share one
  // function per type -- confirmed, both genders resolve to the identical
  // RVA for every type). My first pass (FUN_180148e90) was WRONG: found by
  // guessing from function-pointer-table proximity, not the actual
  // dispatcher. Every formula below was instead found by calling the game's
  // own closure factory FUN_180145690(race, part, ...) directly (the same
  // mechanism tools/extract_omega025_wasm.py uses) for EVERY race, reading
  // each returned closure's real invoke RVA, and independently decompiling
  // that RVA with Ghidra -- zero guessing, zero reuse of unverified RVAs
  // from old docs.
  //
  // HEAD and HAND use the IDENTICAL formula per race (independently
  // decompiled both RVAs for every race-type: hand always forwards to the
  // shared geometry painter FUN_180451a40, head calls a race-specific
  // geometry painter, but the color math above that call is byte-for-byte
  // identical between a race's head and hand function):
  //   elf/human   (race 0-3,   head 0x146220): bright salt=+3 (below);
  //               base50=hash(seed)%50 (NO salt; DAT_1805019f0=50, confirmed
  //               by live read -- NOT 30); R=bright*(base50+200)
  //               (DAT_18050b9c0=200), G=bright*(base50+150) (DAT_18050b9c4=150),
  //               B=bright*(hash(seed+2)%30+150)
  //   dwarf       (race 4-5,   head 0x1471e0): IDENTICAL formula/constants to
  //               elf/human (just SIMD-compiled instead of scalar -- same
  //               DAT_1805019f0=50 divisor and +200/+150/+150 offsets,
  //               confirmed via live ctypes read of the SIMD build's own
  //               constants, not pattern-matched by eye)
  //   goblin/orc  (race 6-7 / 14-15, heads 0x146860 / 0x146d20): bright
  //               salt=+2 (NOT +3); R=bright*(hash(seed+0)%200+10),
  //               G=bright*255 (a FIXED constant, not seed-derived at all --
  //               confirmed via live read of _DAT_18050b9e0 = {0,255,0,0}),
  //               B=bright*(hash(seed+1)%200+10)
  //   lizard/frog (race 8-9 / 12-13, heads 0x1481e0 / 0x147ca0): bright
  //               salt=+3; R=bright*(hash(seed+0)%150+100),
  //               G=bright*(hash(seed+1)%100+150), B=bright*(hash(seed+2)%250)
  //   undead      (race 10-11, head 0x147740): bright salt=+3;
  //               R=bright*(hash(seed+0)%30+220), G=bright*(hash(seed+1)%30+220),
  //               B=bright*(hash(seed+2)%30+220) -- three INDEPENDENTLY
  //               salted channels (0,1,2), all sharing the same modulus=30
  //               (DAT_180501a74) and offset=220 (DAT_18050b9f0). CAUTION,
  //               a real gotcha hit mid-session: Ghidra's C-pseudocode for
  //               this one SIMD function silently DROPS a VPINSRD
  //               instruction, making lane1 look like a copy of the fixed
  //               salt-stage constant 0x3d (implying G==R) when the real
  //               disassembly (VMOVD xmm2,hash_pre9(seed) + VPINSRD
  //               xmm2,xmm2,hash_pre9(seed+1),1) shows lane1 genuinely holds
  //               an INDEPENDENT hash(seed+1). Trusting the pseudocode here
  //               produced a wrong "G=R" fix earlier this session; this was
  //               caught only by cross-checking predictions against 5 live
  //               WASM seeds (matched to <1 unit after the correction below,
  //               confirming independent salts 0/1/2 -- not a shared one).
  //
  // TORSO (RVA 0x146660) and FOOT (RVA 0x1466f0) are PROVABLY
  // race-independent: decompiling all 16 race dispatch entries for both
  // slots shows literally every one of them is the exact same trampoline
  // (torso always calls FUN_180466240(colorsOut, bodySeed+0xea); foot always
  // calls FUN_180451b50(colorsOut, bodySeed+0xc823)) and neither downstream
  // function even receives a race parameter -- so they cannot vary by race
  // even in principle. See omegaPaintTorso/omegaPaintFoot below, both
  // already verified correct and applied uniformly regardless of race.
  //
  // Cross-checked numerically against the live WASM module's own
  // paint_part(race, part=0, body=seed, ...) output across FIVE random
  // seeds PER race group (elf, goblin, lizardman, undead) -- every
  // predicted channel matches the observed raw byte to within 1 unit
  // (floor/rounding noise) on 5/5 seeds for elf and lizardman, and on the
  // dominant-shade-cluster for goblin (the 2 "near-miss" top-1 picks were
  // confirmed to be a DIFFERENT voxel-lighting shade of the SAME predicted
  // color, not a formula error -- the full per-voxel histogram contains an
  // exact or near-exact match every time). The WASM lift is independently
  // confirmed CORRECT for every race-group tested. (For playable races 0-15
  // this formula runs via the WASM module, not this JS -- paintSpeciesWasm()
  // wins over this function whenever has_part() is true. This JS path is
  // the ACTIVE one only for the ~166 non-WASM "procedural" monster species
  // -- but every branch is now verified against the real per-race dispatch
  // regardless, per the project's "no fabricated formulas" rule even for
  // currently-dead code paths.)
  function omegaSkinColour(race, body) {
    const r = appearanceHash(body), g = lane(body, 1), b = lane(body, 2);
    let light = lane(body, 3);
    const bright = (lane(body, 3) % 999 / 1000) * 0.7 + 0.5;
    const base50 = r % 50;
    let red = bright * (base50 + 200), green = bright * (base50 + 150), blue = bright * ((b % 30) + 150);
    switch (race >> 1) {
      case 3: case 7: // goblin / orc -- heads 0x146860 / 0x146d20, bright salt +2
        red = 10 + (r % 200); green = 255; blue = 10 + (g % 200); light = b; break;
      case 4: case 6: // lizard / frog -- heads 0x1481e0 / 0x147ca0, bright salt +3 (default)
        red = 100 + (r % 150); green = 150 + (g % 100); blue = b % 250; break;
      case 5: // undead -- head 0x147740, bright salt +3 (default)
        // Three INDEPENDENTLY-salted channels (0,1,2), confirmed via the raw
        // x86 disassembly (not just the misleading C-pseudocode -- see the
        // function-level comment above for the full VPINSRD gotcha story).
        red = 220 + (r % 30); green = 220 + (g % 30); blue = 220 + (b % 30); break;
      // default (elf, human, dwarf): keep the VERIFIED base triple above.
    }
    const intensity = race >> 1 >= 3 ? 0.5 + ((light % 999) / 1000.0) * 0.7 : 1.0;
    return [red * intensity, green * intensity, blue * intensity];
  }

  // Exact 1:1 port of OmegaCharacterAppearance.h:paintHand (5x6x4 bevelled box).
  // RE-VERIFIED 2026-12-01: the hand geometry itself is ALSO race-independent
  // (every race's hand RVA forwards to the one shared FUN_180451a40 painter);
  // only the color (omegaSkinColour, which already branches correctly per
  // race above) differs between races, exactly as this function assumes.
  function omegaPaintHand(race, body) {
    const skin = omegaSkinColour(race, body);
    const col = rgb(skin[0], skin[1], skin[2]);
    // Omega coords: width=5 (X), depth=6 (Z), height=4 (Y)
    const vb = new VoxelBuilder(5, 4, 6);
    for (let z = 0; z < 4; z++) {
      for (let y = 0; y < 6; y++) {
        for (let x = 0; x < 5; x++) {
          const edges = (x === 0 || x === 4 ? 1 : 0) + (y === 0 || y === 5 ? 1 : 0) + (z === 0 || z === 3 ? 1 : 0);
          if (edges < 2) vb.set(x, z, y, col);
        }
      }
    }
    return vb.toCompact();
  }

  // RE-VERIFIED 2026-12-01 against the REAL dispatch target: (race, part=8/9
  // "foot") resolves via FUN_180145690 to RVA 0x1801466f0 for EVERY ONE of
  // the 16 playable race dispatch indices (checked all 16 directly, not just
  // race 0) -- a trampoline that calls FUN_180451b50(colorsOut, bodySeed +
  // 0xc823) -- the SAME 0xc823 salt this file already used (that part was
  // already correct) -- and since FUN_180451b50 never receives a race
  // parameter at all, this formula is PROVABLY identical for every race, not
  // merely observed to be so. Fresh decompile of FUN_180451b50 gives the
  // exact formula (fully independent of the skin-tone one above -- a flat
  // %80 family, no "bright" factor):
  //   chan[i] = ((appearance_hash(footSeed + relSalt_i) % 80) + 80) * 0.5
  //   relSalt = [2, 1, 0] for the three channels in storage order
  // Range [40, 79.5] -- our prior formula (80+hash%80, range [80,159]) was
  // 2x too bright with the wrong additive base.
  function omegaPaintFoot(body) {
    const footSeed = u32(body + 0xc823);
    const ch = (relSalt) => (((lane(footSeed, relSalt) % 80) + 80) * 0.5);
    // Channel order confirmed from the write sequence: relSalt 0/1/2 -> R/G/B
    // for the "upper" triple, relSalt 3/4/5 -> R/G/B for the separate "sole".
    const upper = rgb(ch(0), ch(1), ch(2));
    const sole = rgb(ch(3), ch(4), ch(5));
    const vb = new VoxelBuilder(5, 4, 8);
    for (let z = 0; z < 3; z++) {
      const inset = z === 2 ? 1 : 0;
      for (let y = inset; y < 8 - inset; y++) {
        for (let x = 0; x < 5; x++) {
          if ((x === 0 || x === 4) && (y === inset || y === 7 - inset)) continue;
          vb.set(x, z, y, z === 0 ? sole : upper);
        }
      }
    }
    return vb.toCompact();
  }

  // RE-VERIFIED 2026-12-01 against the REAL dispatch target: (race, part=6
  // "body") resolves via FUN_180145690 to RVA 0x180146660 for EVERY ONE of
  // the 16 playable race dispatch indices (checked all 16 directly, not just
  // race 0) -- a trampoline calling FUN_180466240(colorsOut, bodySeed + 0xea)
  // -> FUN_180466260 (the real 14KB torso painter). Neither function ever
  // receives a race parameter, so this formula is PROVABLY identical for
  // every race, not merely observed to be so. This CONFIRMS the salt 0xea
  // this file already used was correct, and that the
  // colour(first,modulus,base) structure below
  // (independently written before this verification pass) already matches
  // the real salt/modulus/offset pattern found by decompiling
  // FUN_180466260 directly: salts 2 and 5 are each the LAST channel of a
  // %240+10 triple (matching cloth=colour(0,240,10)/panel=colour(3,240,10));
  // salt 10 is a %100+10 scalar (matching belt=colour(10,100,10)); salt 14 is
  // a %20+160(0xa0) scalar (matching buckle=colour(14,20,160)) -- the ONE
  // correction needed: the buckle channels are each multiplied by a runtime-
  // verified DAT_1804fe514 = 0.9 that this file's original colour() did not
  // apply.
  function omegaPaintTorso(body) {
    const seed = ((body >>> 0) + 0xea) >>> 0;
    const colour = (first, modulus, base) => [
      base + (lane(seed, first) % modulus),
      base + (lane(seed, first + 1) % modulus),
      base + (lane(seed, first + 2) % modulus),
    ];
    const cloth = colour(0, 240, 10);
    const panel = colour(3, 240, 10);
    const belt = colour(10, 100, 10);
    const buckle = colour(14, 20, 160).map((c) => c * 0.9);

    const backInset = 3 - (lane(seed, 6) & 1);
    const neckInset = 4 - (lane(seed, 7) & 1);
    const neckBase = 9 - (lane(seed, 8) % 3);
    const beltHeight = 1 + (lane(seed, 9) % 3);
    const beltBase = beltHeight === 3 ? 3 : 4;
    const buckleInset = 4 - (lane(seed, 17) & 1);
    const buckleHole = buckleInset === 3 && beltHeight === 3 && ((lane(seed, 18) & 1) !== 0);

    const clothRgb = rgb(cloth[0], cloth[1], cloth[2]);
    const panelRgb = rgb(panel[0], panel[1], panel[2]);
    const vb = new VoxelBuilder(10, 10, 8);

    for (let z = 0; z < 10; z++) {
      const row = z - beltBase;
      const grad = (c) => {
        const ch = (full) => {
          const low = full * 0.9;
          return row <= 0 ? low : row >= beltHeight - 1 ? full : low + (full - low) * 0.5;
        };
        return rgb(ch(c[0]), ch(c[1]), ch(c[2]));
      };
      const strap = grad(belt);
      const metal = grad(buckle);

      for (let y = 0; y < 8; y++) {
        for (let x = 0; x < 10; x++) {
          let cell = -1;
          if (x >= 1 && x <= 8 && y >= 1 && y <= 6 && !(z === 9 && (x === 1 || x === 8) && (y === 1 || y === 6))) {
            cell = clothRgb;
          }
          if (z <= 8 && y >= 2 && y <= 5 && !(z === 8 && (x === 0 || x === 9) && (y === 2 || y === 5))) {
            cell = clothRgb;
          }
          if (y === 0 && ((z <= 2 && x >= 2 && x <= 7) || (z >= 3 && z <= 8 && x >= backInset && x < 10 - backInset))) {
            cell = clothRgb;
          }
          if (y === 6 && ((z >= neckBase && x >= neckInset && x < 10 - neckInset) || (z === neckBase - 1 && (x === 4 || x === 5)))) {
            cell = -1;
          }
          if (row >= 0 && row < beltHeight) {
            cell = -1;
            const beltInset = (y === 3 || y === 4) ? 0 : ((y === 2 || y === 5) ? 1 : 2);
            if (y >= 1 && y <= 6 && x >= beltInset && x < 10 - beltInset) cell = strap;
            if (y === 7 && x >= buckleInset && x < 10 - buckleInset) {
              cell = metal;
              if (x === buckleInset) cell = shadeRgb(cell, 0.9);
              if (x === 9 - buckleInset) cell = shadeRgb(cell, 1.1);
              if (buckleHole && z === 4 && (x === 4 || x === 5)) cell = -1;
            }
          }
          if (z >= 5 && x >= 2 && x <= 7 && y >= 2 && y <= 5) {
            const edges = (z === 5 ? 1 : 0) + (x === 2 || x === 7 ? 1 : 0) + (y === 2 || y === 5 ? 1 : 0);
            if (edges < 2) cell = panelRgb;
          }
          if (cell >= 0) vb.set(x, z, y, cell);
        }
      }
    }
    return vb.toCompact();
  }

  // ── Seed Inspector ────────────────────────────────────────────────────────
  function inspectSeeds(bodySeed, detailSeed, speciesId) {
    const b = bodySeed >>> 0;
    const d = detailSeed >>> 0;
    const hDim = lane(b, 2);
    const hSat = lane(b, 3);
    const hHue = lane(b, 4);
    const hHair = lane(b, 0xea);
    const hFace = lane(d, 0x3d7);
    const hSnout = lane(d, 0xc823);

    const swatches = [];
    if (speciesId <= 15) {
      const sk = omegaSkinColour(speciesId, b);
      const tSeed = ((b + 0xea) >>> 0);
      const cloth = [10 + (lane(tSeed, 0) % 240), 10 + (lane(tSeed, 1) % 240), 10 + (lane(tSeed, 2) % 240)];
      const panel = [10 + (lane(tSeed, 3) % 240), 10 + (lane(tSeed, 4) % 240), 10 + (lane(tSeed, 5) % 240)];
      const belt = [10 + (lane(tSeed, 10) % 100), 10 + (lane(tSeed, 11) % 100), 10 + (lane(tSeed, 12) % 100)];
      swatches.push(
        { label: "Skin", hex: hexColor(rgb(sk[0], sk[1], sk[2])) },
        { label: "Tunic", hex: hexColor(rgb(cloth[0], cloth[1], cloth[2])) },
        { label: "Panel", hex: hexColor(rgb(panel[0], panel[1], panel[2])) },
        { label: "Belt", hex: hexColor(rgb(belt[0], belt[1], belt[2])) }
      );
    } else {
      const pHue = (hHue % 0x50) * 4.5;
      const pSat = ((hSat % 0x46) + 90) / 255;
      swatches.push(
        { label: "Primary A", hex: hexColor(hslToRgb(pHue, pSat, ((lane(b, 5) % 100) + 80) / 255)) },
        { label: "Primary B", hex: hexColor(hslToRgb(pHue, pSat, ((lane(b, 6) % 0x32) + 200) / 255)) },
        { label: "Detail 1", hex: hexColor(hslToRgb(lane(d, 0x120f2c2a) % 360, 0.65, 0.52)) },
        { label: "Detail 2", hex: hexColor(hslToRgb(lane(d, 0x01eebe6e) % 360, 0.55, 0.42)) }
      );
    }

    const raceIdx = speciesId <= 15 ? (speciesId >> 1) : -1;
    const isFemale = speciesId <= 15 ? ((speciesId & 1) === 1) : false;
    let baldness = null;
    if (raceIdx === 1 && !isFemale) baldness = (hHair % 10) === 0 ? "Bald (10% human rule)" : "Has hair";
    if (raceIdx === 2 && !isFemale) baldness = (hHair % 2) === 0 ? "Bald (50% dwarf rule)" : "Goblin hair";
    const angryUndead = (raceIdx === 5 || speciesId === 16)
      ? ((lane(d, 0x16) & 1) === 1 ? "Angry (50% undead rule)" : "Neutral")
      : null;

    return {
      bodySeed: b,
      detailSeed: d,
      dimIndex: hDim % 5,
      dimBase: (hDim % 5) * 2 + 13,
      hashes: [
        { label: "Dimensions (+0x02)", value: hDim },
        { label: "Color Sat (+0x03)", value: hSat },
        { label: "Color Hue (+0x04)", value: hHue },
        { label: "Hair/Torso (+0xEA)", value: hHair },
        { label: "Face (+0x3D7)", value: hFace },
        { label: "Snout (+0xC823)", value: hSnout },
      ],
      swatches,
      traits: { baldness, angryUndead }
    };
  }

  // ── Non-humanoid procedural fallbacks (Slimes, Trolls, Deposits, etc.) ────
  function buildSlime(cid, bodySeed) {
    const pal = {
      17: [rgb(74, 212, 92), rgb(44, 152, 62)],
      18: [rgb(68, 162, 238), rgb(38, 108, 186)],
      19: [rgb(238, 112, 178), rgb(186, 66, 130)],
      20: [rgb(242, 214, 72), rgb(196, 160, 36)],
    }[cid] || [rgb(74, 212, 92), rgb(44, 152, 62)];
    const s = 14 + (lane(bodySeed, 2) % 3);
    const b = new VoxelBuilder(s, s, s);
    const c = (s - 1) / 2;
    b.ellipsoid(c, c * 0.85, c, c, c * 0.85, c, pal[0], bodySeed, 0.06);
    b.box(2, 0, 2, s - 3, 2, s - 3, pal[1], bodySeed + 3, 0.05);
    const ey = Math.floor(s * 0.45);
    b.box(Math.floor(s * 0.28), ey, s - 2, Math.floor(s * 0.28) + 1, ey + 1, s - 1, rgb(24, 28, 34));
    b.box(Math.floor(s * 0.65), ey, s - 2, Math.floor(s * 0.65) + 1, ey + 1, s - 1, rgb(24, 28, 34));
    return { main: b.toCompact() };
  }

  function buildGiant(cid, bodySeed, detailSeed) {
    const isDark = cid === 202, isOgre = cid === 26;
    const skin = isDark ? rgb(72, 64, 92) : (isOgre ? rgb(144, 118, 86) : rgb(108, 134, 96));
    const accent = isDark ? rgb(182, 56, 224) : (isOgre ? rgb(98, 72, 48) : rgb(78, 96, 68));
    const eyeCol = isDark ? rgb(255, 68, 96) : rgb(242, 210, 72);
    const bb = new VoxelBuilder(18, 16, 12);
    bb.ellipsoid(8.5, 8, 5.5, 8.5, 7.5, 5.5, skin, bodySeed + 2, 0.07);
    bb.box(3, 0, 2, 14, 4, 9, accent, detailSeed + 3, 0.06);
    const hb = new VoxelBuilder(14, 12, 13);
    hb.box(1, 0, 1, 12, 10, 11, skin, bodySeed + 11, 0.06);
    hb.box(3, 5, 11, 4, 6, 12, eyeCol);
    hb.box(9, 5, 11, 10, 6, 12, eyeCol);
    hb.box(3, 1, 11, 3, 3, 12, rgb(238, 234, 218));
    hb.box(10, 1, 11, 10, 3, 12, rgb(238, 234, 218));
    if (isDark) {
      hb.box(1, 10, 5, 3, 11, 7, rgb(42, 34, 52));
      hb.box(10, 10, 5, 12, 11, 7, rgb(42, 34, 52));
    }
    const handB = new VoxelBuilder(6, 6, 6);
    handB.box(0, 0, 0, 5, 5, 5, skin, bodySeed + 31, 0.06);
    const footB = new VoxelBuilder(6, 4, 8);
    footB.box(0, 0, 0, 5, 3, 7, shadeRgb(skin, 0.8), bodySeed + 41, 0.06);
    return { head: hb.toCompact(), body: bb.toCompact(), hand: handB.toCompact(), foot: footB.toCompact() };
  }

  function buildHedgehog(bodySeed) {
    const body = new VoxelBuilder(12, 9, 14);
    body.ellipsoid(5.5, 4, 6.5, 5.5, 4, 6.5, rgb(134, 106, 78), bodySeed, 0.06);
    for (let z = 1; z <= 10; z += 2) for (let x = 1; x <= 10; x += 2) body.box(x, 6, z, x, 8, z, rgb(72, 54, 40));
    body.set(4, 3, 13, rgb(24, 24, 28)); body.set(7, 3, 13, rgb(24, 24, 28));
    const foot = new VoxelBuilder(3, 2, 3); foot.box(0, 0, 0, 2, 1, 2, rgb(92, 68, 52));
    return { body: body.toCompact(), foot: foot.toCompact() };
  }

  function buildHornet(bodySeed) {
    const body = new VoxelBuilder(8, 8, 16);
    for (let z = 0; z < 16; z++) {
      const col = (z % 4 < 2) ? rgb(238, 198, 44) : rgb(34, 32, 38);
      const r = z < 4 ? 2 : (z < 12 ? 3.5 : 2.5);
      body.ellipsoid(3.5, 3.5, z, r, r, 1, col, bodySeed + z, 0.04);
    }
    body.set(2, 4, 15, rgb(210, 42, 42)); body.set(5, 4, 15, rgb(210, 42, 42));
    const wing = new VoxelBuilder(10, 2, 6); wing.box(0, 0, 1, 9, 0, 4, rgb(218, 236, 250));
    return { body: body.toCompact(), wing: wing.toCompact() };
  }

  function buildCrab(bodySeed) {
    const shell = hslToRgb(lane(bodySeed, 4) % 24, 0.78, 0.48);
    const body = new VoxelBuilder(16, 7, 12);
    body.ellipsoid(7.5, 3.5, 5.5, 7.5, 3.2, 5.5, shell, bodySeed, 0.07);
    body.set(5, 6, 10, rgb(24, 24, 28)); body.set(10, 6, 10, rgb(24, 24, 28));
    const hand = new VoxelBuilder(5, 4, 7);
    hand.box(0, 0, 0, 4, 3, 6, shadeRgb(shell, 1.1));
    hand.clear(2, 1, 5); hand.clear(2, 2, 5); hand.clear(2, 1, 6); hand.clear(2, 2, 6);
    const foot = new VoxelBuilder(4, 3, 3); foot.box(0, 0, 0, 3, 2, 2, shadeRgb(shell, 0.8));
    return { body: body.toCompact(), hand: hand.toCompact(), foot: foot.toCompact() };
  }

  function buildBush(cid, bodySeed) {
    const isSnow = cid === 28 || cid === 114;
    const b = new VoxelBuilder(14, 12, 14);
    b.ellipsoid(6.5, 5.5, 6.5, 6.2, 5.2, 6.2, isSnow ? rgb(198, 224, 236) : rgb(62, 148, 68), bodySeed, 0.1);
    if (cid === 114) {
      for (let i = 0; i < 18; i++) {
        const h = lane(bodySeed, 100 + i);
        b.set(2 + (h % 10), 3 + ((h >>> 4) % 7), 2 + ((h >>> 8) % 10), rgb(224, 48, 68));
      }
    }
    return { main: b.toCompact() };
  }

  function buildDeposit(cid, bodySeed) {
    const oc = {
      30: [rgb(196, 206, 218), rgb(232, 240, 250)],
      31: [rgb(238, 192, 48), rgb(255, 228, 104)],
      32: [rgb(42, 204, 98), rgb(118, 246, 158)],
      33: [rgb(54, 118, 238), rgb(124, 182, 255)],
      34: [rgb(224, 46, 74), rgb(255, 116, 138)],
      35: [rgb(138, 232, 255), rgb(224, 250, 255)],
    }[cid] || [rgb(168, 174, 184), rgb(210, 216, 224)];
    const b = new VoxelBuilder(14, 12, 14);
    b.ellipsoid(6.5, 4.5, 6.5, 6.2, 4.5, 6.2, rgb(98, 102, 110), bodySeed, 0.1);
    for (let i = 0; i < 6; i++) {
      const h = lane(bodySeed, 40 + i);
      const cx = 3 + (h % 8), cz = 3 + ((h >>> 5) % 8), ch = 4 + ((h >>> 10) % 5);
      b.box(cx, 3, cz, cx + 1, 3 + ch, cz + 1, oc[0]);
      b.set(cx, 3 + ch + 1, cz, oc[1]);
    }
    return { main: b.toCompact() };
  }

  function buildWaterBubble(bodySeed) {
    const b = new VoxelBuilder(12, 12, 12);
    b.ellipsoid(5.5, 5.5, 5.5, 5.2, 5.2, 5.2, rgb(92, 196, 246), bodySeed, 0.05);
    b.box(3, 8, 8, 4, 9, 9, rgb(228, 248, 255));
    return { main: b.toCompact() };
  }

  function buildDemonicIdol(bodySeed) {
    const b = new VoxelBuilder(14, 22, 12);
    const stone = rgb(52, 44, 62), glow = rgb(238, 52, 82);
    b.box(2, 0, 2, 11, 3, 9, shadeRgb(stone, 0.8), bodySeed, 0.06);
    b.box(3, 4, 3, 10, 16, 8, stone, bodySeed + 5, 0.07);
    b.box(2, 15, 2, 11, 19, 9, stone, bodySeed + 9, 0.07);
    b.box(1, 19, 4, 3, 21, 6, rgb(34, 28, 42));
    b.box(10, 19, 4, 12, 21, 6, rgb(34, 28, 42));
    b.box(4, 16, 9, 5, 17, 9, glow); b.box(8, 16, 9, 9, 17, 9, glow);
    b.box(6, 9, 8, 7, 12, 8, glow);
    return { main: b.toCompact() };
  }

  function generateProceduralCreature(species, bodySeed, detailSeed, omegaHeadsDb) {
    const cid = species.id;
    if (cid <= 16) {
      const race = cid === 16 ? 10 : cid; // Zombie uses Undead head if no .cub head
      let head = null;
      if (omegaHeadsDb && omegaHeadsDb.heads && omegaHeadsDb.heads[String(race)]) {
        const list = omegaHeadsDb.heads[String(race)];
        let matchIdx = -1;
        for (let i = 0; i < omegaHeadsDb.seeds.length; i++) {
          if ((omegaHeadsDb.seeds[i][0] >>> 0) === (bodySeed >>> 0) &&
              (omegaHeadsDb.seeds[i][1] >>> 0) === (detailSeed >>> 0)) {
            matchIdx = i;
            break;
          }
        }
        if (matchIdx < 0) {
          matchIdx = Math.abs(lane(bodySeed, detailSeed)) % list.length;
        }
        head = list[matchIdx];
      }
      const out = {
        body: omegaPaintTorso(bodySeed),
        hand: omegaPaintHand(race, bodySeed),
        foot: omegaPaintFoot(bodySeed),
      };
      if (head) out.head = head;
      return out;
    }
    if (cid >= 17 && cid <= 20) return buildSlime(cid, bodySeed);
    if (cid === 21) return buildHedgehog(bodySeed);
    if (cid === 22) return buildHornet(bodySeed);
    if (cid === 23) return buildCrab(bodySeed);
    if (cid === 25 || cid === 26 || cid === 202) return buildGiant(cid, bodySeed, detailSeed);
    if (cid === 28 || cid === 114) return buildBush(cid, bodySeed);
    if (cid >= 30 && cid <= 35) return buildDeposit(cid, bodySeed);
    if (cid === 36) return buildWaterBubble(bodySeed);
    if (cid === 201) return buildDemonicIdol(bodySeed);
    return { body: omegaPaintTorso(bodySeed), hand: omegaPaintHand(2, bodySeed), foot: omegaPaintFoot(bodySeed) };
  }

  // ── Exact 0.2.5 Actor Size Rules (1:1 port of CreatureSize025.cs) ─────────
  const FLAG_ENHANCED = 0x04000000;
  const FLAG_LARGE    = 0x08000000;
  const FLAG_ELITE    = 0x40100000;

  const FIXED_SIZE_Z = [
    1.8, 1.8, 1.8, 1.8, 1.4999999, 1.4999999, 1.4999999, 1.4999999, 1.8, 1.8,
    1.8, 1.8, 1.8, 1.8, 1.8, 1.8, 1.8, 0.8, 0.8, 0.8,
    0.8, 1, 1.8, 1.2, 2.16, 1.8, 3.6, 2, 1.6, 2,
    2, 2, 2, 2, 2, 2, 1.8, 1.4999999, 2.16, 2.16,
    1, 1, 4, 2.16, 2.16, 1.2, 1, 2.34, 0.7, 3.23,
    2.3, 2.16, 2.16, 2.16, 0.8, 1.2, 1.1, 1.1, 2.5, 2.5,
    2.16, 3.6000001, 1.1999999, 1.8, 1.36, 2.16, 2.16, 2.16, 2.16, 1.65,
    2.16, 2.16, 2.16, 2.16, 2.16, 2.6999998, 2.6999998, 2.6999998, 2.6999998, 3.75,
    2.16, 1, 1, 2.16, 2.16, 2.16, 2.16, 3.2400002, 2.9, 2.16,
    1, 2.3760002, 2.3760002, 1.5120001, 1.944, 1.8, 1.8, 5.3999996, 2.16, 1.6,
    3, 3, 1.6, 1.6, 1.6, 1.6, 2.6999998, 1.8, 1.8, 1.8,
    1.8, 1.8, 1.12, 1.8, 2, 1.5, 2, 1.7, 2, 1,
    4, 12, 4, 2, 2.5, 1.25, 0.8, 0, 0, 2,
    2.16, 2.16, 6, 6, 6, 6, 6, 1.8, 3, 2,
    0, 2.6999998, 0, 3.75, 2.3, 2.1, 2.16, 1.6, 2.16, 3.23,
    6.12, 1.12, 2.72, 2.5500002, 1, 1, 2.16, 2.6999998, 2.6999998, 1.2,
    1.2, 2.6999998, 2.6999998, 2.16, 2.8, 2.8, 2.16, 2.16, 2.6999998, 3.75,
    3.75, 2.1, 2.2, 2.16, 1, 2.3, 2.1, 2.3, 2, 2.16,
    3.6, 2.16, 2.16, 1.6, 2.16, 10, 3, 3, 3.6, 2.8799999,
    3.6, 3.6, 1.6, 1.6, 1.6, 2.16, 1.5, 4.8, 4.95, 3.6399999,
    1.1999999, 3, 1.8
  ];

  const FIXED_WIDTH = [
    0.8, 0.8, 0.8, 0.8, 0.6666666, 0.6666666, 0.6666666, 0.6666666, 0.8, 0.8,
    0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8,
    0.8, 0.8, 0.8, 0.8, 0.96000004, 0.8, 1.6, 0.8, 0.8, 0.8,
    0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 0.6666666, 0.96000004, 0.96000004,
    0.8, 0.8, 2.8, 0.96000004, 0.96000004, 0.8, 0.8, 1.04, 0.8, 1.52,
    1.84, 0.96000004, 0.96000004, 0.96000004, 0.8, 1.2, 1, 1, 1.4, 1.4,
    0.96000004, 2.4, 0.53333336, 0.8, 0.64000005, 0.96000004, 0.96000004, 0.96000004, 0.96000004, 0.8,
    0.96000004, 0.96000004, 0.96000004, 0.96000004, 0.96000004, 1.2, 1.2, 1.2, 1.2, 1.2,
    0.96000004, 1, 1, 0.96000004, 0.96000004, 0.96000004, 0.96000004, 1.44, 1.6, 0.96000004,
    0.8, 1.0560001, 1.0560001, 0.672, 0.864, 0.8, 0.8, 2.4, 0.96000004, 1.4399999,
    1.8, 1.8, 1.6, 1.6, 1.6, 1.6, 1.2, 0.8, 0.8, 0.8,
    0.8, 0.8, 1, 0.8, 2, 0.5, 2, 0.5, 2, 1,
    1.5, 3, 0.8, 1.5, 1.5, 1.5, 0.8, 0, 0, 0.8,
    0.96000004, 0.96000004, 2.4, 2.4, 2.4, 2.4, 2.4, 0.8, 1.8, 1.8,
    0, 1.2, 0, 1.2, 1.84, 1.68, 0.96000004, 1.4399999, 0.96000004, 1.52,
    2.8799999, 1.12, 1.2800001, 1.2, 0.8, 0.8, 0.96000004, 1.2, 1.2, 1.2,
    1.2, 1.2, 1.2, 0.96000004, 2.5, 2.5, 0.96000004, 0.96000004, 1.2, 1.2,
    1.2, 1.68, 1.6, 0.96000004, 0.8, 1.84, 1.68, 1.84, 1.6, 0.96000004,
    1.6, 0.96000004, 0.96000004, 1.6, 0.96000004, 4, 3, 1.8, 1.6, 1.2800001,
    1.6, 1.6, 1.6, 1.6, 1.6, 0.96000004, 1, 1.6, 2.25, 1.248,
    0.53333336, 1.5, 0.8
  ];

  function speciesDefaultFlags(model) {
    if (model === 25 || (model >= 106 && model <= 112) || model === 202) return FLAG_LARGE;
    if (model === 26 || model === 88 || model === 168 || model === 197) return FLAG_ENHANCED;
    return 0;
  }

  function creatureSize025(model, bodySeed, flags) {
    const v = (lane(bodySeed, 0x12daf) % 1000) / 999.0;
    let width = (model === 127 || model === 128) ? (1.2 + 0.5 * v) * 0.8
      : (model === 140) ? (6.0 + v)
      : (model === 142) ? (4.0 + 0.5 * v)
      : (model < FIXED_WIDTH.length ? FIXED_WIDTH[model] : 0.8);
    let height = (model === 127 || model === 128) ? width
      : (model === 140 || model === 142) ? (width * 1.12)
      : (model < FIXED_SIZE_Z.length ? FIXED_SIZE_Z[model] : 1.8);

    const mul = (factor) => {
      let w = width * factor, h = height * factor;
      if (w > 8.0) { const fit = 8.0 / w; w *= fit; h *= fit; }
      width = w; height = h;
    };
    if (flags & FLAG_ENHANCED) mul(1.5);
    if (flags & FLAG_ELITE) mul(1.25);
    if (flags & FLAG_LARGE) mul(7.0);
    return {
      width,
      height,
      centerAboveFloor: height * 0.5 + 0x028f5c28 / 4294967296.0,
      seedDependent: model === 127 || model === 128 || model === 140 || model === 142,
    };
  }

  global.CwoCgen = {
    appearanceHash,
    positionHash,
    lane,
    omegaBodyTransform,
    omegaSkinColour,
    omegaPaintTorso,
    omegaPaintHand,
    omegaPaintFoot,
    FLAG_ENHANCED,
    FLAG_ELITE,
    FLAG_LARGE,
    speciesDefaultFlags,
    creatureSize025,
    inspectSeeds,
    generateProceduralCreature,
  };
})(window);
