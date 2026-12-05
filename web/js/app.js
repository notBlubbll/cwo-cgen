/**
 * Cube World Omega — 3D Creature Viewer (203 / 203 full coverage)
 * Uses exact part transforms from Cube World 2019 Creature.cpp + Animation.cpp
 * and byte-identical Omega 0.2.x playable character painters.
 */

(function () {
  "use strict";

  const VOXEL_SCALE = 0.5;
  const DEG2RAD = Math.PI / 180;

  // ── Face-Culled Voxel Mesher ──────────────────────────────────────────────
  // 6 faces: [dx, dy, dz, shade, 4 quad vertices in CCW order]
  const FACES = [
    { dir: [ 1, 0, 0], shade: 0.85, verts: [[1,0,1],[1,0,0],[1,1,0],[1,1,1]] }, // +X
    { dir: [-1, 0, 0], shade: 0.85, verts: [[0,0,0],[0,0,1],[0,1,1],[0,1,0]] }, // -X
    { dir: [ 0, 1, 0], shade: 1.00, verts: [[0,1,1],[1,1,1],[1,1,0],[0,1,0]] }, // +Y (top)
    { dir: [ 0,-1, 0], shade: 0.64, verts: [[0,0,0],[1,0,0],[1,0,1],[0,0,1]] }, // -Y (bottom)
    { dir: [ 0, 0, 1], shade: 0.94, verts: [[0,0,1],[1,0,1],[1,1,1],[0,1,1]] }, // +Z (front)
    { dir: [ 0, 0,-1], shade: 0.88, verts: [[1,0,0],[0,0,0],[0,1,0],[1,1,0]] }, // -Z (back)
  ];

  // pivotMode: "center" | "tail" (hangs from front edge Z=sz) | "wing" (pivot at Z=0)
  function buildCulledMesh(part, mirrorX, wireframe, pivotMode, opacity) {
    const [sx, sy, sz] = part.d;
    const palette = part.p;
    const voxels = part.v;

    const occ = new Uint8Array(sx * sy * sz);
    const strideZ = sx;
    const strideY = sx * sz;
    for (let i = 0; i < voxels.length; i += 4) {
      const vx = mirrorX ? (sx - 1 - voxels[i]) : voxels[i];
      const vy = voxels[i + 1];
      const vz = voxels[i + 2];
      if (vx >= 0 && vx < sx && vy >= 0 && vy < sy && vz >= 0 && vz < sz) {
        occ[vx + vz * strideZ + vy * strideY] = 1;
      }
    }

    const positions = [];
    const normals = [];
    const colors = [];
    const cx = sx * 0.5;
    const cy = sy * 0.5;
    // Animation.cpp:3717: tail translates by (-sizeX/2, -sizeY_cw, -sizeZ_cw/2) -> in Three.js Z = CW Y, so cz = sz
    const cz = pivotMode === "tail" ? sz : (pivotMode === "wing" ? 0 : sz * 0.5);

    for (let i = 0; i < voxels.length; i += 4) {
      const vx = mirrorX ? (sx - 1 - voxels[i]) : voxels[i];
      const vy = voxels[i + 1];
      const vz = voxels[i + 2];
      const rgb = palette[voxels[i + 3]];
      const r0 = ((rgb >> 16) & 0xff) / 255;
      const g0 = ((rgb >> 8) & 0xff) / 255;
      const b0 = (rgb & 0xff) / 255;

      for (let f = 0; f < 6; f++) {
        const face = FACES[f];
        const nx = vx + face.dir[0];
        const ny = vy + face.dir[1];
        const nz = vz + face.dir[2];
        if (nx >= 0 && nx < sx && ny >= 0 && ny < sy && nz >= 0 && nz < sz) {
          if (occ[nx + nz * strideZ + ny * strideY]) continue;
        }
        const sh = face.shade;
        const r = r0 * sh, g = g0 * sh, b = b0 * sh;
        const q = face.verts;
        const idx = [0, 1, 2, 0, 2, 3];
        for (let k = 0; k < 6; k++) {
          const p = q[idx[k]];
          positions.push(
            (vx + p[0] - cx) * VOXEL_SCALE,
            (vy + p[1] - cy) * VOXEL_SCALE,
            (vz + p[2] - cz) * VOXEL_SCALE
          );
          normals.push(face.dir[0], face.dir[1], face.dir[2]);
          colors.push(r, g, b);
        }
      }
    }

    const geom = new THREE.BufferGeometry();
    geom.setAttribute("position", new THREE.Float32BufferAttribute(positions, 3));
    geom.setAttribute("normal", new THREE.Float32BufferAttribute(normals, 3));
    geom.setAttribute("color", new THREE.Float32BufferAttribute(colors, 3));
    const op = (typeof opacity === "number") ? opacity : 1.0;
    // Renderer.cpp:1671-1673 — AppearanceFlagSpiritForm (Wraith) halves alpha and renders translucent + double-sided
    const mat = new THREE.MeshLambertMaterial({
      vertexColors: true,
      wireframe: !!wireframe,
      transparent: op < 1.0,
      opacity: op,
      depthWrite: op >= 1.0,
      side: op < 1.0 ? THREE.DoubleSide : THREE.FrontSide,
    });
    const mesh = new THREE.Mesh(geom, mat);
    return { mesh, triangles: positions.length / 9, voxelCount: voxels.length / 4 };
  }

  // Convert Cube World vector (X, Y_forward, Z_up) -> Three.js (X, Y_up, Z_forward)
  function cwToThree(v) {
    return [v[0] * VOXEL_SCALE, v[2] * VOXEL_SCALE, v[1] * VOXEL_SCALE];
  }

  // Exact CW right-handed ZYX rotation [rx, ry, rz] (degrees) -> Three.js Quaternion.
  // Swapping Y<->Z (det = -1) negates every angle and swaps Y<->Z: Rz*Ry*Rx -> Ry_t(-rz)*Rz_t(-ry)*Rx_t(-rx).
  function cwEulerToQuat(rxDeg, ryDeg, rzDeg) {
    return new THREE.Quaternion().setFromEuler(
      new THREE.Euler(-rxDeg * DEG2RAD, -rzDeg * DEG2RAD, -ryDeg * DEG2RAD, "YZX")
    );
  }

  // Exact Animation.cpp:4317-4335 wing orientation: Rx(wingsRot) * Ry(beat) * Rz(-90) * Rx(90)
  function cwWingQuat(wingsRotDeg, isLeft) {
    const q = new THREE.Quaternion();
    q.multiply(cwEulerToQuat(wingsRotDeg, 0, 0));
    q.multiply(cwEulerToQuat(0, isLeft ? -45 : 45, 0));
    q.multiply(cwEulerToQuat(0, 0, -90));
    q.multiply(cwEulerToQuat(90, 0, 0));
    return q;
  }

  // Rotate a CW vector around CW X axis by deg (for parts inside m_bodyMatrix: chest, head, tail)
  function cwRotX(v, deg) {
    if (!deg) return v;
    const r = deg * DEG2RAD, c = Math.cos(r), s = Math.sin(r);
    return [v[0], v[1] * c - v[2] * s, v[1] * s + v[2] * c];
  }

  // ── App State ─────────────────────────────────────────────────────────────
  let scene, camera, renderer, gridHelper, ambientLight, sunLight, fillLight, rimLight;
  let modelRoot = null;
  let partGroups = {};
  let CATALOG = {};
  let BUNDLES = {};
  // Species whose painter colour comes from the CRT's global rand() rather than the creature
  // seeds (verified against the real DLL, see tools/omega_025_wasm.cpp).  The viewer shows the
  // srand(1) draw, so the seed-input notes must not claim these parts are seed-driven.
  const RAND_COLOURED = new Set([17, 18, 19, 20, 23, 24]);
  let OMEGA_WASM = null;
  let currentId = null;
  let currentCategory = "ALL";
  let wireframeMode = false;
  let autoRotate = false;
  let showGrid = true;
  let explodeAmount = 0;
  let posePreset = null;   // active behaviour-mode pose preset key, or null (POSE_PRESETS)
  let lightingMode = "studio";
  let presetIdx = 0;
  let sizeFlags = 0;
  let headVariant = 0;

  const EXPR_NAMES = ["0: NEUTRAL", "1: HAPPY", "2: ANGRY", "3: SAD", "4: SURPRISED", "5: BLINK", "6: SPECIAL"];
  const SEED_PRESETS = [
    [0x62B3F1E4, 0x111C2121],
    [0x00000000, 0x00000000],
    [0x12345678, 0x9ABCDEF0],
    [0x00000001, 0x00000001],
    [0xCAFEBABE, 0xDEADBEEF],
    [0x20261129, 0x000007EB],
  ];
  const WASM_SLOTS = [
    [0, "head"], [1, "eyes"], [2, "leftHand"], [3, "rightHand"],
    [4, "leftShoulder"], [5, "rightShoulder"], [6, "body"],
    [8, "leftFoot"], [9, "rightFoot"], [10, "leftWing"], [11, "rightWing"], [12, "tail"],
  ];

  function paintPartWasm(race, partId, bodySeed, detailSeed, variant) {
    if (!OMEGA_WASM || !OMEGA_WASM.has_part(race >>> 0, partId >>> 0)) return null;
    const { paint_part, get_header_ptr, get_rgb_ptr, memory } = OMEGA_WASM;
    const rc = paint_part(race >>> 0, partId >>> 0, bodySeed >>> 0, detailSeed >>> 0, variant >>> 0);
    if (rc !== 0) return null;
    const hdr = new Uint32Array(memory.buffer, get_header_ptr(), 4);
    const w = hdr[0], d = hdr[1], h = hdr[2], byteLen = hdr[3];
    const raw = new Uint8Array(memory.buffer, get_rgb_ptr(), byteLen);
    const palette = [];
    const palMap = new Map();
    const v = [];
    let off = 0;
    for (let z = 0; z < h; z++) {
      for (let y = 0; y < d; y++) {
        for (let x = 0; x < w; x++) {
          const r = raw[off], g = raw[off + 1], b = raw[off + 2];
          off += 3;
          if (r || g || b) {
            const rr = r >= 128 ? 255 : r * 2;
            const gg = g >= 128 ? 255 : g * 2;
            const bb = b >= 128 ? 255 : b * 2;
            const rgb = (rr << 16) | (gg << 8) | bb;
            let idx = palMap.get(rgb);
            if (idx === undefined) { idx = palette.length; palMap.set(rgb, idx); palette.push(rgb); }
            v.push(x, z, y, idx);
          }
        }
      }
    }
    return { d: [w, h, d], p: palette, v };
  }

  function paintSpeciesWasm(race, bodySeed, detailSeed, variant) {
    if (!OMEGA_WASM) return null;
    const out = {};
    let count = 0;
    for (const [partId, slotName] of WASM_SLOTS) {
      const p = paintPartWasm(race, partId, bodySeed, detailSeed, variant);
      if (p && p.v.length > 0) { out[slotName] = p; count++; }
    }
    return count > 0 ? out : null;
  }

  const orbit = {
    theta: 0.6,
    phi: 1.18,
    radius: 24,
    targetTheta: 0.6,
    targetPhi: 1.18,
    targetRadius: 24,
    target: new THREE.Vector3(0, 4, 0),
    desiredTarget: new THREE.Vector3(0, 4, 0),
  };

  function initScene() {
    const container = document.getElementById("viewport");
    const canvas = document.getElementById("viewer-canvas");

    scene = new THREE.Scene();
    scene.background = new THREE.Color(0x0b0e17);

    camera = new THREE.PerspectiveCamera(42, container.clientWidth / container.clientHeight, 0.1, 800);
    renderer = new THREE.WebGLRenderer({ canvas, antialias: true, preserveDrawingBuffer: true });
    renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
    renderer.setSize(container.clientWidth, container.clientHeight, false);

    ambientLight = new THREE.AmbientLight(0xd8e4ff, 0.58);
    scene.add(ambientLight);
    sunLight = new THREE.DirectionalLight(0xfff6e5, 0.85);
    sunLight.position.set(35, 60, 40);
    scene.add(sunLight);
    fillLight = new THREE.DirectionalLight(0x74a9ff, 0.35);
    fillLight.position.set(-40, 25, -35);
    scene.add(fillLight);
    rimLight = new THREE.DirectionalLight(0xffd28a, 0.22);
    rimLight.position.set(0, 20, -45);
    scene.add(rimLight);

    gridHelper = new THREE.GridHelper(60, 30, 0x2c3852, 0x171d2c);
    scene.add(gridHelper);

    setupInput(canvas);

    window.addEventListener("resize", () => {
      const w = container.clientWidth, h = container.clientHeight;
      if (w <= 0 || h <= 0) return;
      camera.aspect = w / h;
      camera.updateProjectionMatrix();
      renderer.setSize(w, h, false);
    });

    function tick() {
      requestAnimationFrame(tick);
      if (autoRotate) orbit.targetTheta += 0.006;
      orbit.theta += (orbit.targetTheta - orbit.theta) * 0.14;
      orbit.phi += (orbit.targetPhi - orbit.phi) * 0.14;
      orbit.radius += (orbit.targetRadius - orbit.radius) * 0.14;
      orbit.target.lerp(orbit.desiredTarget, 0.14);

      const sinPhi = Math.sin(orbit.phi);
      camera.position.set(
        orbit.target.x + orbit.radius * sinPhi * Math.sin(orbit.theta),
        orbit.target.y + orbit.radius * Math.cos(orbit.phi),
        orbit.target.z + orbit.radius * sinPhi * Math.cos(orbit.theta)
      );
      camera.lookAt(orbit.target);
      renderer.render(scene, camera);
    }
    tick();
  }

  function setupInput(canvas) {
    let mode = null, lastX = 0, lastY = 0, pinchDist = 0;
    canvas.addEventListener("contextmenu", e => e.preventDefault());
    canvas.addEventListener("mousedown", e => {
      mode = (e.button === 2 || e.shiftKey) ? "pan" : "orbit";
      lastX = e.clientX; lastY = e.clientY;
    });
    window.addEventListener("mouseup", () => { mode = null; });
    window.addEventListener("mousemove", e => {
      if (!mode) return;
      const dx = e.clientX - lastX, dy = e.clientY - lastY;
      lastX = e.clientX; lastY = e.clientY;
      if (mode === "orbit") {
        orbit.targetTheta -= dx * 0.009;
        orbit.targetPhi = Math.max(0.12, Math.min(Math.PI - 0.12, orbit.targetPhi - dy * 0.009));
      } else {
        const panScale = orbit.radius * 0.0018;
        const right = new THREE.Vector3().setFromMatrixColumn(camera.matrix, 0);
        const up = new THREE.Vector3().setFromMatrixColumn(camera.matrix, 1);
        orbit.desiredTarget.addScaledVector(right, -dx * panScale);
        orbit.desiredTarget.addScaledVector(up, dy * panScale);
      }
    });
    canvas.addEventListener("wheel", e => {
      e.preventDefault();
      orbit.targetRadius = Math.max(4, Math.min(140, orbit.targetRadius * (e.deltaY > 0 ? 1.12 : 0.89)));
    }, { passive: false });
    canvas.addEventListener("touchstart", e => {
      if (e.touches.length === 1) { mode = "orbit"; lastX = e.touches[0].clientX; lastY = e.touches[0].clientY; }
      else if (e.touches.length === 2) {
        mode = "pinch";
        pinchDist = Math.hypot(e.touches[0].clientX - e.touches[1].clientX, e.touches[0].clientY - e.touches[1].clientY);
      }
    }, { passive: true });
    canvas.addEventListener("touchmove", e => {
      if (mode === "orbit" && e.touches.length === 1) {
        const dx = e.touches[0].clientX - lastX, dy = e.touches[0].clientY - lastY;
        lastX = e.touches[0].clientX; lastY = e.touches[0].clientY;
        orbit.targetTheta -= dx * 0.01;
        orbit.targetPhi = Math.max(0.12, Math.min(Math.PI - 0.12, orbit.targetPhi - dy * 0.01));
      } else if (mode === "pinch" && e.touches.length === 2) {
        const d = Math.hypot(e.touches[0].clientX - e.touches[1].clientX, e.touches[0].clientY - e.touches[1].clientY);
        if (pinchDist > 0) orbit.targetRadius = Math.max(4, Math.min(140, orbit.targetRadius * (pinchDist / d)));
        pinchDist = d;
      }
    }, { passive: true });
    canvas.addEventListener("touchend", () => { mode = null; });
  }

  function fmtHex(v) {
    return "0x" + (v >>> 0).toString(16).padStart(8, "0").toUpperCase();
  }

  // Confirmed 2026-12-01 (.opencode-findings/cwo-cgen-port-visual-match-confirmed-2026-12-01.md,
  // re-confirmed against two independent reference screenshots + a fresh recheck): Cube World
  // Omega's own character screen displays BODY/DETAIL with their 8 hex digits in the OPPOSITE
  // order from the real 32-bit seed value (e.g. the screen shows "901F3B26" for the real value
  // 0x62B3F109 -- a plain 8-character string reversal, not a byte swap). This is a display-side
  // quirk of that screen, not a bug in this port's generator (independently proven bit-exact
  // against the real DLL for every playable race/part). The toggle below lets you type/paste
  // digits straight off that screen without doing the reversal by hand.
  function isReversedHexMode() {
    const el = document.getElementById("seed-reversed-toggle");
    return !!(el && el.checked);
  }

  function reverseHex8(u32val) {
    return (u32val >>> 0).toString(16).padStart(8, "0").split("").reverse().join("");
  }

  function parseSeedInput(el, fallback) {
    const raw = (el.value || "").trim();
    if (!raw) return fallback >>> 0;
    const hexPart = (raw.startsWith("0x") || raw.startsWith("0X")) ? raw.slice(2) : raw;
    const isHex = /^[0-9a-fA-F]+$/.test(hexPart) && hexPart.length > 0;
    if (isReversedHexMode() && isHex) {
      const reversed = hexPart.padStart(8, "0").slice(-8).split("").reverse().join("");
      const val = parseInt(reversed, 16);
      return Number.isFinite(val) ? (val >>> 0) : (fallback >>> 0);
    }
    const val = (raw.startsWith("0x") || raw.startsWith("0X"))
      ? parseInt(raw, 16)
      : (/^[0-9a-fA-F]+$/.test(raw) && /[a-fA-F]/.test(raw) ? parseInt(raw, 16) : parseInt(raw, 10));
    return Number.isFinite(val) ? (val >>> 0) : (fallback >>> 0);
  }

  function getSeeds() {
    return {
      body: parseSeedInput(document.getElementById("seed-body"), 0x62B3F1E4),
      detail: parseSeedInput(document.getElementById("seed-detail"), 0x111C2121),
    };
  }

  // Keeps the displayed text in whichever convention the toggle currently selects, so
  // prev/next/RAND/presets round-trip correctly instead of double-applying the reversal.
  function setSeeds(body, detail) {
    const rev = isReversedHexMode();
    document.getElementById("seed-body").value = rev ? ("0x" + reverseHex8(body)) : fmtHex(body);
    document.getElementById("seed-detail").value = rev ? ("0x" + reverseHex8(detail)) : fmtHex(detail);
  }

  function disposeModel() {
    if (!modelRoot) return;
    modelRoot.traverse(obj => {
      if (obj.isMesh) {
        if (obj.geometry) obj.geometry.dispose();
        if (obj.material) obj.material.dispose();
      }
    });
    scene.remove(modelRoot);
    modelRoot = null;
    partGroups = {};
  }

  // Behaviour-mode pose presets -- VIEWER-SIDE APPROXIMATIONS (marked UNK in the UI).
  // Keys are raw binary evidence tokens (see index.html tooltips for the sites); the
  // per-slot position deltas added on top of the rig025 placements are INVENTED: no
  // binary data maps a behaviour mode to part transforms yet (render boundary documented
  // in .opencode-findings/cwo-behavior-modes-and-viewer-states-2026-12-05.md). Unknown
  // slot names are ignored, so a preset simply touches nothing on creatures lacking it.
  const POSE_PRESETS = {
    "skill 0xB2": {
      head: [0, -0.3, 0.4],
      leftHand: [-0.4, -0.4, -0.6], rightHand: [0.6, 1.0, 1.0], hand: [0.2, 0.4, 0.4],
    },
    "mode 10": {
      body: [0, -1.2, 0], head: [0, -0.8, 0.2], tail: [0, -0.6, 0],
      leftHand: [0, -0.5, 0], rightHand: [0, -0.5, 0], hand: [0, -0.5, 0],
      leftFoot: [0, -0.6, 0], rightFoot: [0, -0.6, 0], foot: [0, -0.6, 0],
      leftWing: [0, -0.6, 0], rightWing: [0, -0.6, 0], wing: [0, -0.6, 0],
    },
    "mode 6 / 0xA4": {
      leftHand: [0.3, -1.2, 0], rightHand: [-0.3, -1.2, 0], hand: [0, -1.2, 0],
      leftFoot: [-0.3, 0, 0], rightFoot: [0.3, 0, 0], foot: [0, 0, 0],
      leftWing: [1.0, -0.6, 0], rightWing: [-1.0, -0.6, 0], wing: [0, -0.6, 0],
    },
  };

  function applyExplode() {
    const pd = posePreset ? POSE_PRESETS[posePreset] : null;
    for (const [slot, info] of Object.entries(partGroups)) {
      const d = (pd && pd[slot]) ? new THREE.Vector3(pd[slot][0], pd[slot][1], pd[slot][2]) : null;
      for (let i = 0; i < info.meshes.length; i++) {
        const m = info.meshes[i];
        const bp = info.basePositions[i];
        const dir = bp.lengthSq() > 0.01 ? bp.clone().normalize() : new THREE.Vector3(0, 1, 0);
        m.position.copy(bp).addScaledVector(dir, explodeAmount * 5.0);
        if (d) m.position.add(d);
      }
    }
  }

  function frameModel(root) {
    const box = new THREE.Box3().setFromObject(root);
    if (box.isEmpty()) return;
    root.position.y -= box.min.y;
    box.setFromObject(root);
    const center = new THREE.Vector3(), size = new THREE.Vector3();
    box.getCenter(center);
    box.getSize(size);
    const maxDim = Math.max(size.x, size.y, size.z, 4);
    orbit.desiredTarget.copy(center);
    orbit.targetRadius = Math.max(9, maxDim * 2.1);
  }

  // Live 0.2.5 body_seed scale modulation (RVA 0x140E60):
  // Every species' hand/foot/body/head scale is modulated by 0.95 + (lane(body, salt) % 1000) / 999 * 0.1.
  // Since rig025 was extracted at seed 0x62B3F1E4, we multiply by factor(currentBody) / factor(0x62B3F1E4).
  function scaleRatio(bodySeed, salt) {
    const f = (b) => 0.95 + ((window.CwoCgen.lane(b, salt) % 1000) / 999.0) * 0.1;
    return f(bodySeed) / f(0x62B3F1E4);
  }

  // Exact 0.2.5 DLL rig025 (RVA 0x140e60) + Animation.cpp placement for every slot
  function computeSlotPlacements(species, slot, pose, omegaTransform, hasHandSlot, bodySeed) {
    const rig = species.rig025;
    const isQuad = !!(pose && pose.quadruped);
    const rHand = scaleRatio(bodySeed, 0x1656a09);
    const rFoot = scaleRatio(bodySeed, 0xc3ae);
    const rBody = scaleRatio(bodySeed, 0x3a0d2);
    const rHead = scaleRatio(bodySeed, 0x2655);
    const b = rig ? rig.body : { pos: [0, 0, -5], rot: [0, 0, 0], scale: 1.0 };
    const bodyRotX = b.rot ? b.rot[0] : 0;

    if (slot === "main") {
      const s = b.scale * rBody;
      return [{ pos: [0, 0, 0], scale: s, quat: cwEulerToQuat(b.rot[0], b.rot[1], b.rot[2]), mirror: false, pivot: "center" }];
    }
    if (slot === "body") {
      const sc = omegaTransform ? omegaTransform.torsoScale : (b.scale * rBody);
      // Animation.cpp:3479,3660: m_bodyMatrix rotates by chestRotation before translating chestPosition
      return [{
        pos: cwToThree(cwRotX(b.pos, bodyRotX)),
        scale: sc,
        quat: cwEulerToQuat(b.rot[0], b.rot[1], b.rot[2]),
        mirror: false,
        pivot: "center",
      }];
    }
    if (slot === "head") {
      const h = rig ? rig.head : { pos: [0, 0.5, 5], rot: [0, 0, 0], scale: 1.01 };
      const rawPos = omegaTransform ? [0, omegaTransform.headY, omegaTransform.headZ] : h.pos;
      const sc = omegaTransform ? omegaTransform.headScale : (h.scale * rHead);
      // Animation.cpp:3729-3738: head position is inside m_bodyMatrix (rotated by chestRotation), orientation undoes it
      return [{
        pos: cwToThree(cwRotX(rawPos, bodyRotX)),
        scale: sc,
        quat: cwEulerToQuat(h.rot[0], h.rot[1], h.rot[2]),
        mirror: false,
        pivot: "center",
      }];
    }
    if (slot === "eyes") {
      const h = rig ? rig.head : { pos: [0, 0.5, 5], rot: [0, 0, 0], scale: 1.01 };
      const rawPos = omegaTransform ? [0, omegaTransform.headY, omegaTransform.headZ] : h.pos;
      const sc = (omegaTransform ? omegaTransform.headScale : (h.scale * rHead)) + 0.002;
      return [{
        pos: cwToThree(cwRotX(rawPos, bodyRotX)),
        scale: sc,
        quat: cwEulerToQuat(h.rot[0], h.rot[1], h.rot[2]),
        mirror: false,
        pivot: "center",
      }];
    }
    if (slot === "tail") {
      const t = rig ? rig.tail : { pos: [0, 0, -6], rot: [0, 0, 0], scale: 0.8 };
      // Animation.cpp:3707-3718: tail is inside m_bodyMatrix, translated by chestPos + tailPos, rotated by tailRotation
      const tp = cwRotX([b.pos[0] + t.pos[0], b.pos[1] + t.pos[1], b.pos[2] + t.pos[2]], bodyRotX);
      return [{
        pos: cwToThree(tp),
        scale: t.scale * b.scale * rBody,
        quat: cwEulerToQuat(bodyRotX + t.rot[0], t.rot[1], t.rot[2]),
        mirror: false,
        pivot: "tail",
      }];
    }
    if (slot === "leftHand" || slot === "rightHand") {
      const isLeft = slot === "leftHand";
      const h = rig ? (isLeft ? rig.leftHand : rig.rightHand) : { pos: [isLeft ? -6 : 6, 0, 0], rot: [0, 0, 0], scale: 1.0 };
      const sc = omegaTransform ? omegaTransform.handScale : (h.scale * rHand);
      const useBipedHang = !isQuad && species.id !== 23 && Math.abs(h.pos[2]) < 0.01 && Math.abs(h.rot[0]) < 0.01;
      const py = useBipedHang ? (h.pos[1] + 2.1) : h.pos[1];
      const pz = useBipedHang ? (h.pos[2] - 4.1) : h.pos[2];
      return [{
        pos: cwToThree([h.pos[0], py, pz]),
        scale: sc,
        quat: cwEulerToQuat(h.rot[0], h.rot[1], h.rot[2]),
        mirror: false,
        pivot: "center",
      }];
    }
    if (slot === "hand") {
      const lh = rig ? rig.leftHand : { pos: [-6, 0, 0], rot: [0, 0, 0], scale: 1.0 };
      const rh = rig ? rig.rightHand : { pos: [6, 0, 0], rot: [0, 0, 0], scale: 1.0 };
      const useBipedHang = !isQuad && species.id !== 23 && Math.abs(rh.pos[2]) < 0.01 && Math.abs(rh.rot[0]) < 0.01;
      const lpy = useBipedHang ? (lh.pos[1] + 2.1) : lh.pos[1], lpz = useBipedHang ? (lh.pos[2] - 4.1) : lh.pos[2];
      const rpy = useBipedHang ? (rh.pos[1] + 2.1) : rh.pos[1], rpz = useBipedHang ? (rh.pos[2] - 4.1) : rh.pos[2];
      // Animation.cpp:4265,4305: left hand is unmirrored, right hand is mirrored
      return [
        { pos: cwToThree([lh.pos[0], lpy, lpz]), scale: lh.scale * rHand, quat: cwEulerToQuat(lh.rot[0], lh.rot[1], lh.rot[2]), mirror: false, pivot: "center" },
        { pos: cwToThree([rh.pos[0], rpy, rpz]), scale: rh.scale * rHand, quat: cwEulerToQuat(rh.rot[0], rh.rot[1], rh.rot[2]), mirror: true,  pivot: "center" },
      ];
    }
    if (slot === "leftShoulder" || slot === "rightShoulder") {
      const isLeft = slot === "leftShoulder";
      const h = rig ? (isLeft ? rig.leftHand : rig.rightHand) : { pos: [isLeft ? -8 : 8, 3, 0], scale: 1.0 };
      const rhx = Math.abs(rig ? rig.rightHand.pos[0] : 8);
      const useBipedHang = !isQuad && Math.abs(h.pos[2]) < 0.01;
      const hy = useBipedHang ? (h.pos[1] + 2.1) : h.pos[1];
      const hz = useBipedHang ? (h.pos[2] - 4.1) : h.pos[2];
      // Animation.cpp:373-380: exact shoulder midpoint between hand and neck
      const sp = isLeft
        ? [(rhx * -0.3 + h.pos[0]) * 0.5, (hy - 8.0) * 0.25, (hz + h.pos[2] + 12.0) * 0.5]
        : [(h.pos[0] + rhx * 0.3) * 0.5, (hy - 8.0) * 0.25, (hz + h.pos[2] + 12.0) * 0.5];
      return [{ pos: cwToThree(sp), scale: h.scale * rHand, quat: new THREE.Quaternion(), mirror: false, pivot: "center" }];
    }
    if (slot === "leftFoot" || slot === "rightFoot") {
      const isLeft = slot === "leftFoot";
      const f = rig ? (isLeft ? rig.leftFoot : rig.rightFoot) : { pos: [isLeft ? -3 : 3, 1, -10.5], rot: [0, 0, 0], scale: 0.98 };
      const sc = omegaTransform ? omegaTransform.footScale : (f.scale * rFoot);
      return [{
        pos: cwToThree(f.pos),
        scale: sc,
        quat: cwEulerToQuat(f.rot[0], f.rot[1], f.rot[2]),
        mirror: false,
        pivot: "center",
      }];
    }
    if (slot === "foot") {
      const lf = rig ? rig.leftFoot : { pos: [-3, 1, -10.5], rot: [0, 0, 0], scale: 0.98 };
      const rf = rig ? rig.rightFoot : { pos: [3, 1, -10.5], rot: [0, 0, 0], scale: 0.98 };
      // Animation.cpp:4365,4382: left foot unmirrored, right foot mirrored
      const list = [
        { pos: cwToThree(lf.pos), scale: lf.scale * rFoot, quat: cwEulerToQuat(lf.rot[0], lf.rot[1], lf.rot[2]), mirror: false, pivot: "center" },
        { pos: cwToThree(rf.pos), scale: rf.scale * rFoot, quat: cwEulerToQuat(rf.rot[0], rf.rot[1], rf.rot[2]), mirror: true,  pivot: "center" },
      ];
      if (isQuad && !hasHandSlot && rig) {
        const lh = rig.leftHand, rh = rig.rightHand;
        list.push(
          { pos: cwToThree(lh.pos), scale: lh.scale * rHand, quat: cwEulerToQuat(lh.rot[0], lh.rot[1], lh.rot[2]), mirror: false, pivot: "center" },
          { pos: cwToThree(rh.pos), scale: rh.scale * rHand, quat: cwEulerToQuat(rh.rot[0], rh.rot[1], rh.rot[2]), mirror: true,  pivot: "center" }
        );
      }
      return list;
    }
    if (slot === "leftWing" || slot === "rightWing") {
      const isLeft = slot === "leftWing";
      const w = rig ? (isLeft ? rig.leftWing : rig.rightWing) : { pos: [isLeft ? -3 : 3, -5, 0], rot: [45, 0, 0], scale: 1.0 };
      // Animation.cpp:4313-4340: wings attach in handsMatrix frame (origin), hinged at root edge (y=0)
      return [{
        pos: cwToThree(w.pos),
        scale: w.scale || 1.0,
        quat: cwWingQuat(w.rot ? w.rot[0] : 45, isLeft),
        mirror: false,
        pivot: "wing",
      }];
    }
    if (slot === "wing") {
      const lw = rig ? rig.leftWing : { pos: [-3, -5, 0], rot: [45, 0, 0], scale: 1.0 };
      const rw = rig ? rig.rightWing : { pos: [3, -5, 0], rot: [45, 0, 0], scale: 1.0 };
      // Animation.cpp:4313-4340: both wings use the same single-wing sprite rotated +-45 deg around Y
      return [
        { pos: cwToThree(lw.pos), scale: lw.scale || 1.0, quat: cwWingQuat(lw.rot ? lw.rot[0] : 45, true),  mirror: false, pivot: "wing" },
        { pos: cwToThree(rw.pos), scale: rw.scale || 1.0, quat: cwWingQuat(rw.rot ? rw.rot[0] : 45, false), mirror: false, pivot: "wing" },
      ];
    }
    return [{ pos: [0, 0, 0], scale: 1.0, quat: new THREE.Quaternion(), mirror: false, pivot: "center" }];
  }

  function recolorSkinPart(part, oldSkin, newSkin) {
    if (!part || !part.p) return part;
    const [or, og, ob] = oldSkin;
    const [nr, ng, nb] = newSkin;
    const oMag = Math.max(1, or + og + ob);
    const p2 = part.p.map(c => {
      const r = (c >> 16) & 0xff, g = (c >> 8) & 0xff, b = c & 0xff;
      // Match skin-like palette entries (within shading factor 0.55..1.25 of oldSkin)
      const mag = r + g + b;
      if (mag < 25) return c;
      const k = mag / oMag;
      if (k < 0.55 || k > 1.35) return c;
      const dr = Math.abs(r - or * k), dg = Math.abs(g - og * k), db = Math.abs(b - ob * k);
      if (dr + dg + db < 42) {
        const rr = Math.max(0, Math.min(255, Math.round(nr * k)));
        const gg = Math.max(0, Math.min(255, Math.round(ng * k)));
        const bb = Math.max(0, Math.min(255, Math.round(nb * k)));
        return (rr << 16) | (gg << 8) | bb;
      }
      return c;
    });
    return { d: part.d, p: p2, v: part.v };
  }

  function syncSizeFlagButtons() {
    document.getElementById("flag-enhanced").classList.toggle("active", !!(sizeFlags & window.CwoCgen.FLAG_ENHANCED));
    document.getElementById("flag-elite").classList.toggle("active", !!(sizeFlags & window.CwoCgen.FLAG_ELITE));
    document.getElementById("flag-large").classList.toggle("active", !!(sizeFlags & window.CwoCgen.FLAG_LARGE));
  }

  function loadCreature(cid, keepCamera, keepFlags) {
    const species = CATALOG[String(cid)];
    if (!species) return;
    currentId = species.id;
    if (!keepFlags) {
      sizeFlags = window.CwoCgen.speciesDefaultFlags(species.id);
      syncSizeFlagButtons();
    }

    disposeModel();
    modelRoot = new THREE.Group();

    const seeds = getSeeds();
    const pose = species.pose || {};
    const omegaTransform = species.id <= 15 ? window.CwoCgen.omegaBodyTransform(species.id, seeds.body) : null;

    let partsData = null;
    let wasmParts = paintSpeciesWasm(species.id, seeds.body, seeds.detail, headVariant);
    let usedWasm = !!wasmParts;
    // No closure in the real 0x145690 dispatcher AND no game .cub behind it: cgen.js draws a
    // stand-in shape.  #36 Water Bubble is the only such species today.
    const isApprox = !usedWasm && species.mode === "procedural";

    if (wasmParts) {
      if (species.mode === "hybrid") {
        // Mermaid/Merman: .cub body/hand + live 0.2.5 WASM procedural head
        partsData = Object.assign({}, BUNDLES[String(cid)] || {}, wasmParts);
      } else {
        partsData = wasmParts;
      }
    } else if (species.mode === "procedural") {
      partsData = window.CwoCgen.generateProceduralCreature(species, seeds.body, seeds.detail, null);
    } else {
      partsData = BUNDLES[String(cid)] || {};
    }

    const hasHandSlot = !!(partsData.hand || partsData.leftHand || partsData.rightHand);
    let totalVoxels = 0, totalTriangles = 0;
    const partListEl = document.getElementById("part-list");
    partListEl.innerHTML = "";

    for (const [slot, pData] of Object.entries(partsData)) {
      if (!pData || !pData.v || pData.v.length === 0) continue;

      const placements = computeSlotPlacements(species, slot, pose, omegaTransform, hasHandSlot, seeds.body);
      const isProcSlot = !!(wasmParts && wasmParts[slot]);
      const fname = isProcSlot ? "LIVE 0.2.5" : ((species.parts && species.parts[slot]) || (isApprox ? "approximated" : "procedural"));
      const meshes = [], basePositions = [];
      let slotVoxels = 0;
      const partOpacity = pose.spiritForm ? 0.5 : 1.0;

      for (const pl of placements) {
        const built = buildCulledMesh(pData, pl.mirror, wireframeMode, pl.pivot, partOpacity);
        built.mesh.position.set(pl.pos[0], pl.pos[1], pl.pos[2]);
        built.mesh.scale.setScalar(pl.scale);
        if (pl.quat) built.mesh.quaternion.copy(pl.quat);
        modelRoot.add(built.mesh);
        meshes.push(built.mesh);
        basePositions.push(new THREE.Vector3(pl.pos[0], pl.pos[1], pl.pos[2]));
        slotVoxels += built.voxelCount;
        totalTriangles += built.triangles;
      }

      totalVoxels += slotVoxels;
      partGroups[slot] = { meshes, basePositions, visible: true };

      const row = document.createElement("label");
      row.className = "part-item";
      const badge = fname.endsWith(".cub")
        ? `<span class="file">${fname}</span>`
        : `<span class="badge proc">${fname}</span>`;
      row.innerHTML = `
        <input type="checkbox" checked data-slot="${slot}">
        <span class="name">${slot}${placements.length > 1 ? ` ×${placements.length}` : ""}</span>
        ${badge}
        <span class="voxels">${slotVoxels.toLocaleString()}</span>
      `;
      row.querySelector("input").addEventListener("change", e => {
        const grp = partGroups[slot];
        if (!grp) return;
        grp.visible = e.target.checked;
        grp.meshes.forEach(m => { m.visible = grp.visible; });
      });
      partListEl.appendChild(row);
    }

    const actorSize = window.CwoCgen.creatureSize025(species.id, seeds.body, sizeFlags);
    const neutralSize = window.CwoCgen.creatureSize025(species.id, seeds.body, 0);
    const sizeMult = neutralSize.height > 0 ? (actorSize.height / neutralSize.height) : 1.0;

    if (species.rig025 && species.rig025.entityScale) {
      const [ex, ey, ez] = species.rig025.entityScale;
      if (ex > 0 && ey > 0 && ez > 0) {
        modelRoot.scale.set(ex * sizeMult, ez * sizeMult, ey * sizeMult);
      }
    } else if (omegaTransform && omegaTransform.verticalScale !== 1.0) {
      modelRoot.scale.set(sizeMult, omegaTransform.verticalScale * sizeMult, sizeMult);
    } else if (sizeMult !== 1.0) {
      modelRoot.scale.setScalar(sizeMult);
    }

    scene.add(modelRoot);
    if (explodeAmount > 0 || posePreset) applyExplode();

    if (!keepCamera) {
      orbit.theta = orbit.targetTheta = 0.6;
      orbit.phi = orbit.targetPhi = 1.18;
      frameModel(modelRoot);
    } else {
      const box = new THREE.Box3().setFromObject(modelRoot);
      if (!box.isEmpty()) modelRoot.position.y -= box.min.y;
    }

    updateInspector(species, totalVoxels, totalTriangles, Object.keys(partGroups).length, seeds, usedWasm, isApprox);
    highlightActiveItem(species.id);
    if (window.location.hash !== `#${species.id}`) {
      history.replaceState(null, "", `#${species.id}`);
    }
  }

  function updateInspector(species, voxels, triangles, partCount, seeds, hasRealDll, isApprox) {
    document.getElementById("hud-title").textContent = species.name;
    const pose = species.pose || {};
    const flags = [];
    if (pose.quadruped) flags.push("QUADRUPED");
    if (pose.flying) flags.push("FLYING");
    const modeTxt = hasRealDll ? (species.mode === "hybrid" ? "0.2.5 DLL + .CUB" : "REAL 0.2.5 DLL") : (isApprox ? "APPROXIMATED" : species.mode.toUpperCase());
    document.getElementById("hud-sub").textContent =
      `ID #${species.id} · m=${species.m} g=${species.g} · ${modeTxt}${flags.length ? " · " + flags.join(" / ") : ""}`;

    document.getElementById("info-id").textContent = `#${species.id} (m=${species.m}, g=${species.g})`;
    document.getElementById("info-mode").textContent = hasRealDll
      ? (species.mode === "hybrid" ? "0.2.5 DLL + .cub" : "Real 0.2.5 DLL")
      : (isApprox ? "Approximated (no game model)" : species.mode === "procedural" ? "Procedural (cgen)" : "Game .cub + 0.2.5 Rig");
    document.getElementById("info-arch").textContent = pose.quadruped ? "quadruped" : species.archetype;
    const sz = window.CwoCgen.creatureSize025(species.id, seeds.body, sizeFlags);
    document.getElementById("info-size").textContent = `${sz.width.toFixed(2)} × ${sz.height.toFixed(2)}v${sz.seedDependent ? " (seed)" : ""}`;
    document.getElementById("info-voxels").textContent = voxels.toLocaleString();
    document.getElementById("info-tris").textContent = triangles.toLocaleString();
    document.getElementById("info-parts").textContent = String(partCount);

    const info = window.CwoCgen.inspectSeeds(seeds.body, seeds.detail, species.id);
    document.getElementById("hash-list").innerHTML = info.hashes.map(h =>
      `<div class="hash-row"><span>${h.label}</span><code>0x${h.value.toString(16).padStart(8, "0").toUpperCase()}</code></div>`
    ).join("");
    document.getElementById("swatch-list").innerHTML = info.swatches.map(s =>
      `<div class="swatch" title="${s.label}: ${s.hex}"><span style="background:${s.hex}"></span><small>${s.label}</small></div>`
    ).join("");
    const notes = [];
    if (species.id <= 15) {
      notes.push("HEAD: Body(skin) + Detail(hair/face) + Variant(mood)");
      notes.push("TORSO/HANDS/FEET: Body seed only");
    } else if (species.id === 23) {
      notes.push("shape: Body seed only · base COLOUR: random per spawn (rand)");
    } else if (species.id >= 17 && species.id <= 20) {
      notes.push("BODY shape: Body seed only · base COLOUR: random per spawn (rand)");
    } else if (RAND_COLOURED.has(species.id)) {
      notes.push("shape: Body seed only · base COLOUR: random per spawn (rand)");
    } else if (species.id === 130 || species.id === 131) {
      notes.push("HEAD: 0.2.5 DLL [B+D+V] · BODY/HAND: .cub");
    } else if (hasRealDll) {
      notes.push("ALL PARTS: Body seed only (0.2.5 DLL)");
    } else if (isApprox) {
      notes.push("APPROXIMATED: no procedural closure in the real 0.2.5 DLL and no game .cub — stand-in shape drawn by cgen.js");
    } else {
      notes.push("STATIC .CUB · Part scales modulated by Body seed");
    }
    if (info.traits.baldness) notes.push(`Hair: ${info.traits.baldness}`);
    if (info.traits.angryUndead) notes.push(`Undead: ${info.traits.angryUndead}`);
    document.getElementById("trait-notes").innerHTML = notes.map(n => `<div>${n}</div>`).join("");
  }

  function highlightActiveItem(cid) {
    document.querySelectorAll(".creature-item").forEach(el => {
      el.classList.toggle("active", Number(el.dataset.id) === cid);
    });
  }

  function renderSpeciesList() {
    const q = (document.getElementById("search").value || "").trim().toLowerCase();
    const listEl = document.getElementById("creature-list");
    listEl.innerHTML = "";
    const all = Object.values(CATALOG).sort((a, b) => a.id - b.id);
    const filtered = all.filter(s => {
      if (currentCategory === "PROCEDURAL" && s.mode === "cub") return false;
      else if (currentCategory === "CUB" && s.mode !== "cub") return false;
      else if (currentCategory !== "ALL" && currentCategory !== "PROCEDURAL" && currentCategory !== "CUB" && s.category !== currentCategory) return false;
      if (!q) return true;
      return s.name.toLowerCase().includes(q) || String(s.id) === q || `#${s.id}`.includes(q) || s.category.toLowerCase().includes(q);
    });
    document.getElementById("list-count").textContent = `${filtered.length} / ${all.length}`;
    const frag = document.createDocumentFragment();
    for (const s of filtered) {
      const item = document.createElement("button");
      item.type = "button";
      item.className = "creature-item" + (s.id === currentId ? " active" : "");
      item.dataset.id = String(s.id);
      const hasWasm = !!(OMEGA_WASM && (s.procSlots && s.procSlots.length > 0));
      const tag = hasWasm
        ? (s.mode === "hybrid" ? '<span class="pill hyb">HYB</span>' : '<span class="pill real">0.2.5</span>')
        : s.mode === "procedural" ? '<span class="pill proc" title="Approximated stand-in: the game has no painter closure and no .cub for this species">APPROX</span>'
        : '<span class="pill cub">CUB</span>';
      item.innerHTML = `<span class="cname">${s.name}</span>${tag}<span class="cid">#${s.id}</span>`;
      item.addEventListener("click", () => loadCreature(s.id, false));
      frag.appendChild(item);
    }
    listEl.appendChild(frag);
  }

  function buildCategoryBar() {
    const cats = [
      { key: "ALL", label: "All (203)" },
      { key: "Playable Races", label: "Playable" },
      { key: "PROCEDURAL", label: "Procedural" },
      { key: "CUB", label: ".cub" },
      { key: "Beasts & Pets", label: "Beasts" },
      { key: "Humanoids & Bosses", label: "Bosses" },
      { key: "Monsters & Slimes", label: "Monsters" },
      { key: "Birds & Flying", label: "Birds" },
      { key: "Insects & Crawlers", label: "Insects" },
      { key: "Aquatic", label: "Aquatic" },
      { key: "Plants & Flora", label: "Plants" },
      { key: "Ores & Objects", label: "Objects" },
    ];
    const bar = document.getElementById("cat-bar");
    bar.innerHTML = "";
    for (const c of cats) {
      const b = document.createElement("button");
      b.type = "button";
      b.className = "cat-pill" + (c.key === currentCategory ? " active" : "");
      b.textContent = c.label;
      b.addEventListener("click", () => {
        currentCategory = c.key;
        bar.querySelectorAll(".cat-pill").forEach(x => x.classList.toggle("active", x === b));
        renderSpeciesList();
      });
      bar.appendChild(b);
    }
  }

  function setLighting(preset) {
    lightingMode = preset;
    if (preset === "day") {
      scene.background.setHex(0x8bbbe8);
      ambientLight.intensity = 0.72; sunLight.intensity = 0.95; fillLight.intensity = 0.25; rimLight.intensity = 0.15;
    } else if (preset === "dark") {
      scene.background.setHex(0x06080f);
      ambientLight.intensity = 0.34; sunLight.intensity = 0.75; fillLight.intensity = 0.45; rimLight.intensity = 0.45;
    } else {
      scene.background.setHex(0x0b0e17);
      ambientLight.intensity = 0.58; sunLight.intensity = 0.85; fillLight.intensity = 0.35; rimLight.intensity = 0.22;
    }
  }

  function bindToolbar() {
    document.getElementById("search").addEventListener("input", renderSpeciesList);
    document.getElementById("btn-prev").addEventListener("click", () => loadCreature((currentId + 202) % 203, false));
    document.getElementById("btn-next").addEventListener("click", () => loadCreature((currentId + 1) % 203, false));
    document.getElementById("btn-reset").addEventListener("click", () => {
      // Full reset to viewer defaults
      orbit.theta = orbit.targetTheta = 0.6;
      orbit.phi = orbit.targetPhi = 1.18;
      explodeAmount = 0;
      document.getElementById("explode-range").value = "0";
      wireframeMode = false;
      document.getElementById("btn-wireframe").classList.remove("active");
      showGrid = true;
      gridHelper.visible = true;
      document.getElementById("btn-grid").classList.add("active");
      autoRotate = false;
      document.getElementById("btn-rotate").classList.remove("active");
      setLighting("studio");
      document.getElementById("btn-light").textContent = "LIGHT: STUDIO";
      headVariant = 0;
      document.getElementById("expr-val").value = EXPR_NAMES[0];
      presetIdx = 0;
      setSeeds(SEED_PRESETS[0][0], SEED_PRESETS[0][1]);
      document.getElementById("preset-label").textContent = `PRESET 1 / ${SEED_PRESETS.length}`;
      if (currentId !== null) loadCreature(currentId, false, false);
    });

    const rotBtn = document.getElementById("btn-rotate");
    rotBtn.classList.toggle("active", autoRotate);
    rotBtn.addEventListener("click", () => { autoRotate = !autoRotate; rotBtn.classList.toggle("active", autoRotate); });

    const wfBtn = document.getElementById("btn-wireframe");
    wfBtn.addEventListener("click", () => {
      wireframeMode = !wireframeMode;
      wfBtn.classList.toggle("active", wireframeMode);
      for (const grp of Object.values(partGroups)) grp.meshes.forEach(m => { m.material.wireframe = wireframeMode; });
    });

    const gridBtn = document.getElementById("btn-grid");
    gridBtn.classList.toggle("active", showGrid);
    gridBtn.addEventListener("click", () => { showGrid = !showGrid; gridHelper.visible = showGrid; gridBtn.classList.toggle("active", showGrid); });

    document.getElementById("btn-light").addEventListener("click", e => {
      const order = ["studio", "day", "dark"];
      const next = order[(order.indexOf(lightingMode) + 1) % order.length];
      setLighting(next);
      e.target.textContent = `LIGHT: ${next.toUpperCase()}`;
    });

    document.getElementById("explode-range").addEventListener("input", e => {
      explodeAmount = parseFloat(e.target.value) || 0;
      applyExplode();
    });

    // Behaviour-mode pose presets (provenance + UNK labelling live in index.html #pose-note).
    const syncPoseButtons = () => {
      document.querySelectorAll("#pose-bar [data-pose]").forEach(b =>
        b.classList.toggle("active", b.dataset.pose === posePreset));
    };
    document.querySelectorAll("#pose-bar [data-pose]").forEach(b => b.addEventListener("click", () => {
      const k = b.dataset.pose;
      posePreset = (posePreset === k) ? null : k;   // second click toggles off
      syncPoseButtons();
      applyExplode();
    }));
    document.getElementById("pose-off").addEventListener("click", () => {
      posePreset = null;
      syncPoseButtons();
      applyExplode();
    });
    // Read-only probe for automated verification; the UI never reads it.
    window.__cgenPose = () => ({
      preset: posePreset,
      slots: Object.fromEntries(Object.entries(partGroups).map(
        ([s, i]) => [s, i.meshes.map(m => m.position.toArray().map(v => +v.toFixed(3)))])),
    });

    document.getElementById("btn-shot").addEventListener("click", () => {
      renderer.render(scene, camera);
      const a = document.createElement("a");
      const sp = CATALOG[String(currentId)];
      a.download = `cwo-cgen-${currentId}-${(sp ? sp.name : "model").toLowerCase().replace(/[^a-z0-9]+/g, "-")}.png`;
      a.href = renderer.domElement.toDataURL("image/png");
      a.click();
    });

    // Clickable Body & Detail Seed controls (CW3-style < > steppers + presets + random)
    const regen = () => { if (currentId !== null) loadCreature(currentId, true, true); };

    const toggleFlag = (bit) => {
      sizeFlags = (sizeFlags & bit) ? (sizeFlags & ~bit) : (sizeFlags | bit);
      syncSizeFlagButtons();
      if (currentId !== null) loadCreature(currentId, false, true);
    };
    document.getElementById("flag-enhanced").addEventListener("click", () => toggleFlag(window.CwoCgen.FLAG_ENHANCED));
    document.getElementById("flag-elite").addEventListener("click", () => toggleFlag(window.CwoCgen.FLAG_ELITE));
    document.getElementById("flag-large").addEventListener("click", () => toggleFlag(window.CwoCgen.FLAG_LARGE));
    document.getElementById("seed-body").addEventListener("change", regen);
    document.getElementById("seed-detail").addEventListener("change", regen);
    document.getElementById("seed-reversed-toggle").addEventListener("change", regen);

    document.getElementById("body-prev").addEventListener("click", () => {
      const s = getSeeds();
      setSeeds((s.body - 1) >>> 0, s.detail);
      regen();
    });
    document.getElementById("body-next").addEventListener("click", () => {
      const s = getSeeds();
      setSeeds((s.body + 1) >>> 0, s.detail);
      regen();
    });
    document.getElementById("detail-prev").addEventListener("click", () => {
      const s = getSeeds();
      setSeeds(s.body, (s.detail - 1) >>> 0);
      regen();
    });
    document.getElementById("detail-next").addEventListener("click", () => {
      const s = getSeeds();
      setSeeds(s.body, (s.detail + 1) >>> 0);
      regen();
    });

    const syncExpr = () => {
      const maxV = (currentId === 10 || currentId === 11) ? 7 : 6;
      headVariant = ((headVariant % maxV) + maxV) % maxV;
      document.getElementById("expr-val").value = EXPR_NAMES[headVariant] || String(headVariant);
    };
    document.getElementById("expr-prev").addEventListener("click", () => { headVariant--; syncExpr(); regen(); });
    document.getElementById("expr-next").addEventListener("click", () => { headVariant++; syncExpr(); regen(); });

    document.getElementById("preset-prev").addEventListener("click", () => {
      presetIdx = (presetIdx - 1 + SEED_PRESETS.length) % SEED_PRESETS.length;
      const [b, d] = SEED_PRESETS[presetIdx];
      setSeeds(b, d);
      document.getElementById("preset-label").textContent = `PRESET ${presetIdx + 1} / ${SEED_PRESETS.length}`;
      regen();
    });
    document.getElementById("preset-next").addEventListener("click", () => {
      presetIdx = (presetIdx + 1) % SEED_PRESETS.length;
      const [b, d] = SEED_PRESETS[presetIdx];
      setSeeds(b, d);
      document.getElementById("preset-label").textContent = `PRESET ${presetIdx + 1} / ${SEED_PRESETS.length}`;
      regen();
    });

    document.getElementById("btn-rand-seed").addEventListener("click", () => {
      setSeeds((Math.random() * 0xffffffff) >>> 0, (Math.random() * 0xffffffff) >>> 0);
      regen();
    });

    window.addEventListener("keydown", e => {
      const t = e.target;
      const isTextEdit = t && (
        t.tagName === "TEXTAREA" ||
        (t.tagName === "INPUT" && !t.readOnly && !["checkbox", "radio", "range", "button", "submit"].includes(t.type))
      );
      if (isTextEdit) return;
      if (e.key === "ArrowRight" || e.key === "ArrowDown") { e.preventDefault(); loadCreature((currentId + 1) % 203, false); }
      else if (e.key === "ArrowLeft" || e.key === "ArrowUp") { e.preventDefault(); loadCreature((currentId + 202) % 203, false); }
    });
  }

  async function init() {
    initScene();
    bindToolbar();
    const status = document.getElementById("load-status");
    try {
      status.textContent = "LOADING 203-SPECIES CATALOG + LIVE 0.2.5 WASM...";
      const [catRes, bunRes, wasmRes] = await Promise.all([
        fetch("sprites/creature-sprites.json"),
        fetch("sprites/creature-bundles.json"),
        fetch("wasm/omega-025.wasm"),
      ]);
      CATALOG = await catRes.json();
      BUNDLES = await bunRes.json();
      if (wasmRes.ok) {
        const wasmBytes = await wasmRes.arrayBuffer();
        const { instance } = await WebAssembly.instantiate(wasmBytes);
        OMEGA_WASM = instance.exports;
      }
      setSeeds(SEED_PRESETS[0][0], SEED_PRESETS[0][1]);
      document.getElementById("preset-label").textContent = `PRESET 1 / ${SEED_PRESETS.length}`;
    } catch (err) {
      status.textContent = "LOAD ERROR: " + err.message;
      console.error(err);
      return;
    }

    buildCategoryBar();
    renderSpeciesList();
    const hashId = parseInt((window.location.hash || "").replace("#", ""), 10);
    const startId = (Number.isFinite(hashId) && CATALOG[String(hashId)]) ? hashId : 0;
    loadCreature(startId, false);
    document.getElementById("loading").classList.add("hidden");
  }

  init();
})();
