// CWO Creature Viewer - Main Application
// ==========================================

// Global state
let scene, camera, renderer, model, parts = {};
let wireframe = false, autoRotate = true;
let BUNDLES = {}, MAP = {};
let currentSpecies = null;

// ==========================================
// SPECIES CONFIGURATION
// From 2019 source: SpeciesType enum
// ==========================================

const SPECIES_TYPE = {
  // SpeciesHumanoid = 3 (bipedal)
  'skeleton': 'h', 'zombie': 'h', 'gnobold': 'h', 'golem': 'h', 'golem-ember': 'h',
  'golem-snow': 'h', 'cyclops': 'h', 'yeti': 'h', 'werewolf': 'h', 'gnoll': 'h',
  'polar-gnoll': 'h', 'minotaur': 'h', 'mole': 'h', 'angel': 'h', 'vampire': 'h',
  'lich': 'h', 'necromancer': 'h', 'dark-cultist': 'h', 'imp': 'h', 'demon-marauder': 'h',
  'hell-demon': 'h', 'halfdemon': 'h', 'insectoid': 'h', 'insect-guard': 'h',
  'old': 'h', 'wizard': 'h', 'witch': 'h', 'jester': 'h', 'dark-jester': 'h',
  'mermaid': 'h', 'merman': 'h', 'anubis': 'h', 'horus': 'h', 'djinn': 'h',
  
  // SpeciesAnimal = 4 (quadruped)
  'wolf': 'q', 'cat': 'q', 'panther': 'q', 'lion': 'q', 'collie': 'q',
  'shepherd-dog': 'q', 'scottish-terrier': 'q', 'dog': 'q', 'alpaca': 'q',
  'alpaca-brown': 'q', 'pig': 'q', 'sheep': 'q', 'cow': 'q', 'turtle': 'q',
  'blue-turtle': 'q', 'lava-turtle': 'q', 'bunny': 'q', 'frog': 'q',
  'mammoth': 'q', 'mammoth-baby': 'q', 'elephant': 'q', 'elephant-baby': 'q',
  'crocodile': 'q', 'rhino': 'q', 'camel': 'q', 'moose': 'q', 'pony': 'q',
  'raccoon': 'q', 'porcupine': 'q', 'koala': 'q', 'beaver': 'q', 'antelope': 'q',
  'giraffe': 'q', 'skull-bull': 'q', 'mana-deer': 'q', 'hyena': 'q',
  'savage-dog': 'q', 'alpha-dog': 'q', 'skeleton-dog': 'q', 'monkey': 'q',
  'makake': 'q', 'snail': 'q',
  
  // Flying
  'bat': 'f', 'crow': 'f', 'chicken': 'f', 'seagull': 'f', 'parrot': 'f',
  'parrot-blue': 'f', 'peacock': 'f', 'flamingo': 'f', 'penguin': 'f',
  'fly': 'f', 'mosquito': 'f', 'midge': 'f', 'ostrich': 'f', 'duckbill': 'f',
};

// Part positions from Animation.cpp (2019 source)
// Source coordinates: X=side (pos=right), Y=forward, Z=up
// Three.js coords: X=side, Y=up, Z=forward
// Conversion: three(x, y, z) = source(x, z, y)
//
// Default humanoid (Creature.h:285-304):
//   headPosition (0, 0.5, 5)   -> three(0, 5, 0.5)
//   chestPosition (0, 0, -5)   -> three(0, -5, 0)
//   handsPosition (6, 0, 0)    -> three(6, 0, 0)
//   feetPosition (3, 1, -10.5) -> three(3, -10.5, 1)
//   tailPosition (0, -8, 2)    -> three(0, 2, -8)

// Exact positions from GenerationAppearance.cpp for each creature type
// All values: source(x, y, z) converted to three(x, z, y)
const CREATURE_DATA = {
  // ===== QUADRUPEDS =====
  'wolf': {
    // headPosition (0, 11, -1), chestPosition (0, 0, -3.5)
    // handsPosition (3, 3, -7.5), feetPosition (3, -4.1, -7.5)
    // tailPosition (0, -5.5, -1)
    head: { x: 0, y: -1, z: 11 },
    body: { x: 0, y: -3.5, z: 0 },
    hand: { x: 3, y: -7.5, z: 3 },
    foot: { x: 3, y: -7.5, z: -4.1 },
    tail: { x: 0, y: -1, z: -5.5 },
    groundY: 7.5,
  },
  'mammoth': {
    // headPosition (0, 9, 2), chestPosition (0, 0, 1)
    // handsPosition (3, 3, -4.1), feetPosition (2.9, -3, -4.1)
    head: { x: 0, y: 2, z: 9 },
    body: { x: 0, y: 1, z: 0 },
    hand: { x: 3, y: -4.1, z: 3 },
    foot: { x: 2.9, y: -4.1, z: -3 },
    groundY: 4.1,
    headScale: 0.4, chestScale: 0.7, handsScale: 0.5, feetScale: 0.5,
  },
  'elephant': {
    // headPosition (0, 9.5, 0.5), chestPosition (0, 0, 1)
    // handsPosition (2.5, 2, -4), feetPosition (2.5, -3, -4)
    head: { x: 0, y: 0.5, z: 9.5 },
    body: { x: 0, y: 1, z: 0 },
    hand: { x: 2.5, y: -4, z: 2 },
    foot: { x: 2.5, y: -4, z: -3 },
    groundY: 4,
  },
  'cat': {
    // headPosition (0, 11, -1) but smaller, similar to wolf
    head: { x: 0, y: -1, z: 8 },
    body: { x: 0, y: -2, z: 0 },
    hand: { x: 2, y: -5, z: 2.5 },
    foot: { x: 2, y: -5, z: -2.5 },
    groundY: 5,
  },
  'lion': {
    // Similar to wolf but larger
    head: { x: 0, y: 0, z: 10 },
    body: { x: 0, y: -2, z: 0 },
    hand: { x: 3, y: -6, z: 3 },
    foot: { x: 3, y: -6, z: -3 },
    groundY: 6,
  },
  
  // ===== HUMANOIDS =====
  'skeleton': {
    // Default humanoid positions
    head: { x: 0, y: 5, z: 0.5 },
    body: { x: 0, y: -5, z: 0 },
    hand: { x: 6, y: 0, z: 0 },
    foot: { x: 3, y: -10.5, z: 1 },
    groundY: 10.5,
  },
  'gnoll': {
    head: { x: 0, y: 5, z: 0.5 },
    body: { x: 0, y: -5, z: 0 },
    hand: { x: 6, y: 0, z: 0 },
    foot: { x: 3, y: -10.5, z: 1 },
    groundY: 10.5,
  },
  'vampire': {
    head: { x: 0, y: 5, z: 0.5 },
    body: { x: 0, y: -5, z: 0 },
    hand: { x: 6, y: 0, z: 0 },
    foot: { x: 3, y: -10.5, z: 1 },
    groundY: 10.5,
  },
  'mole': {
    head: { x: 0, y: 5, z: 0.5 },
    body: { x: 0, y: -5, z: 0 },
    hand: { x: 6, y: 0, z: 0 },
    foot: { x: 3, y: -10.5, z: 1 },
    groundY: 10.5,
  },
  
  // ===== FLYING =====
  'bat': {
    // feetPosition (3, -4, -10), wingsPosition (3, -5, 0)
    // chestRotation = -45, wingsRotation = 45
    head: { x: 0, y: 0, z: 2 },
    body: { x: 0, y: 0, z: 0 },
    wing: { x: 3, y: 0, z: -5 },
    foot: { x: 3, y: -10, z: -4 },
    groundY: 10,
    chestRotation: -45, wingsRotation: 45,
  },
};

// Default positions for unknown creatures
const DEFAULT_HUMANOID = {
  head: { x: 0, y: 5, z: 0.5 },
  body: { x: 0, y: -5, z: 0 },
  hand: { x: 6, y: 0, z: 0 },
  foot: { x: 3, y: -10.5, z: 1 },
  groundY: 10.5,
};

const DEFAULT_QUADRUPED = {
  head: { x: 0, y: 0, z: 8 },
  body: { x: 0, y: -2, z: 0 },
  hand: { x: 3, y: -6, z: 3 },
  foot: { x: 3, y: -6, z: -3 },
  groundY: 6,
};

const DEFAULT_FLYING = {
  head: { x: 0, y: 1, z: 3 },
  body: { x: 0, y: 0, z: 0 },
  wing: { x: 4, y: 0, z: 0 },
  foot: { x: 2, y: -6, z: 0 },
  groundY: 6,
};

// ==========================================
// SEEDING FUNCTIONS
// ==========================================

const NAME_TEMPLATES = [
  "{prefix}ar", "{prefix}or", "{prefix}en", "{prefix}ir", "{prefix}an",
  "{prefix}el", "{prefix}in", "{prefix}on", "{prefix}us", "{prefix}ia",
  "{prefix}ael", "{prefix}ion", "{prefix}ius", "{prefix}ara", "{prefix}ora",
  "{prefix}wyn", "{prefix}wen", "{prefix}mir", "{prefix}ric", "{prefix}gar",
];

const NAME_PREFIXES = [
  "Ael", "Bel", "Cel", "Del", "Fen", "Gal", "Hel", "Ior", "Jor", "Kel",
  "Lor", "Mal", "Nor", "Orl", "Per", "Qar", "Ral", "Sel", "Tar", "Uth",
  "Val", "War", "Xen", "Yor", "Zel", "Aer", "Bor", "Cor", "Dor", "Fer",
];

function appearanceHash(seed, salt) {
  let x = (seed + salt) >>> 0;
  x = ((x ^ 0x3d) * 9) >>> 0;
  x = (x ^ (x >>> 4)) >>> 0;
  x = (x * 0x27d4eb2d) >>> 0;
  x = (x ^ (x >>> 15)) >>> 0;
  return x;
}

function parseSeed(str) {
  str = str.trim();
  if (str.startsWith('0x') || str.startsWith('0X')) return parseInt(str, 16) >>> 0;
  return parseInt(str, 10) >>> 0;
}

function getSeeds() {
  return {
    body: parseSeed(document.getElementById('seed-body').value),
    detail: parseSeed(document.getElementById('seed-detail').value),
    origin: parseSeed(document.getElementById('seed-origin').value),
  };
}

function randomSeed(which) {
  const val = (Math.random() * 0xFFFFFFFF) >>> 0;
  const hex = '0x' + val.toString(16).toUpperCase().padStart(8, '0');
  document.getElementById('seed-' + which).value = hex;
  
  // Also update page-specific inputs if they exist
  const pageInput = document.getElementById('page-seed-' + which);
  if (pageInput) pageInput.value = hex;
  
  updateSeeds();
}

function syncSeeds() {
  // Sync from page inputs to main inputs
  ['body', 'detail', 'origin'].forEach(type => {
    const pageInput = document.getElementById('page-seed-' + type);
    const mainInput = document.getElementById('seed-' + type);
    if (pageInput && mainInput) {
      mainInput.value = pageInput.value;
    }
  });
  updateSeeds();
}

function generateName(originSeed) {
  const hash1 = appearanceHash(originSeed, 0xEA);
  const hash2 = appearanceHash(originSeed, 0xC8);
  const prefix = NAME_PREFIXES[hash1 % NAME_PREFIXES.length];
  const template = NAME_TEMPLATES[hash2 % NAME_TEMPLATES.length];
  return template.replace('{prefix}', prefix);
}

function updateSeeds() {
  const seeds = getSeeds();
  
  // Update generated name
  const name = generateName(seeds.origin);
  document.getElementById('gen-name').textContent = name.toUpperCase();
  
  const seedGenName = document.getElementById('seed-gen-name');
  if (seedGenName) seedGenName.textContent = name.toUpperCase();
  
  // Update hash output
  const hashOutput = document.getElementById('hash-output');
  if (hashOutput) {
    const salts = [
      { name: 'HEAD', salt: 0x00 },
      { name: 'BODY', salt: 0x06 },
      { name: 'HAND', salt: 0x02 },
      { name: 'FOOT', salt: 0x08 },
    ];
    hashOutput.innerHTML = salts.map(s => {
      const hash = appearanceHash(seeds.body, s.salt);
      return `<div class="hash-item"><div class="label">${s.name}</div><div class="value">0x${hash.toString(16).toUpperCase().padStart(8,'0')}</div></div>`;
    }).join('');
  }
}

// ==========================================
// 3D VIEWER
// ==========================================

function initViewer() {
  const container = document.querySelector('.viewer-container');
  const canvas = document.getElementById('viewer-canvas');
  
  scene = new THREE.Scene();
  // Cube World style dark blue-purple sky
  scene.background = new THREE.Color(0x1a1a2e);
  
  camera = new THREE.PerspectiveCamera(45, container.clientWidth / container.clientHeight, 0.1, 1000);
  camera.position.set(20, 15, 20);
  camera.lookAt(0, 5, 0);
  
  renderer = new THREE.WebGLRenderer({ canvas, antialias: true });
  renderer.setSize(container.clientWidth, container.clientHeight);
  renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
  
  // Cube World style lighting
  // Hemisphere light: sky (warm blue) to ground (warm brown)
  const hemi = new THREE.HemisphereLight(0x87ceeb, 0x8b7355, 0.6);
  scene.add(hemi);
  
  // Main sun - warm golden light from upper-right
  const sun = new THREE.DirectionalLight(0xffeedd, 1.0);
  sun.position.set(60, 100, 40);
  scene.add(sun);
  
  // Fill light - soft blue from opposite side (sky bounce)
  const fill = new THREE.DirectionalLight(0x88aacc, 0.35);
  fill.position.set(-40, 30, -50);
  scene.add(fill);
  
  // Rim/back light - subtle warm glow
  const rim = new THREE.DirectionalLight(0xffcc88, 0.25);
  rim.position.set(0, 20, -60);
  scene.add(rim);
  
  // Soft ambient to lift shadows
  scene.add(new THREE.AmbientLight(0x404050, 0.4));
  
  // Grid at Y=0 - softer colors
  const grid = new THREE.GridHelper(30, 15, 0x3a4050, 0x252a35);
  scene.add(grid);
  
  // Mouse controls
  let isDragging = false;
  let prevMouse = { x: 0, y: 0 };
  
  canvas.addEventListener('mousedown', e => {
    isDragging = true;
    prevMouse = { x: e.clientX, y: e.clientY };
  });
  
  canvas.addEventListener('mouseup', () => isDragging = false);
  canvas.addEventListener('mouseleave', () => isDragging = false);
  
  canvas.addEventListener('mousemove', e => {
    if (isDragging && model) {
      model.rotation.y += (e.clientX - prevMouse.x) * 0.01;
    }
    prevMouse = { x: e.clientX, y: e.clientY };
  });
  
  canvas.addEventListener('wheel', e => {
    camera.position.multiplyScalar(e.deltaY > 0 ? 1.1 : 0.9);
    camera.lookAt(0, 5, 0);
  });
  
  // Animation loop
  function animate() {
    requestAnimationFrame(animate);
    if (autoRotate && model) model.rotation.y += 0.005;
    renderer.render(scene, camera);
  }
  animate();
  
  // Resize handler
  window.addEventListener('resize', () => {
    camera.aspect = container.clientWidth / container.clientHeight;
    camera.updateProjectionMatrix();
    renderer.setSize(container.clientWidth, container.clientHeight);
  });
}

function createVoxelMesh(voxels, dims, scale = 0.5) {
  const geometry = new THREE.BufferGeometry();
  const positions = [];
  const colors = [];
  const size = 0.5 * scale;
  
  // .cub format: header [X, Z, Y], voxel loop Y*Z*X
  // So dims = [X, Z, Y] = [width, depth, height]
  // v.x = x (width), v.y = Y (height!), v.z = Z (depth)
  // Three.js: x=width, y=height, z=depth - matches!
  voxels.forEach(v => {
    const x = (v.x - dims[0] / 2) * scale;         // X/width
    const y = (v.y - dims[2] / 2) * scale;         // Y/height (dims[2]!)
    const z = (v.z - dims[1] / 2) * scale;         // Z/depth (dims[1]!)
    const r = ((v.c >> 16) & 0xFF) / 255;
    const g = ((v.c >> 8) & 0xFF) / 255;
    const b = (v.c & 0xFF) / 255;
    
    // Cube faces
    const verts = [
      [x-size,y-size,z+size],[x+size,y-size,z+size],[x+size,y+size,z+size],
      [x-size,y-size,z+size],[x+size,y+size,z+size],[x-size,y+size,z+size],
      [x+size,y-size,z-size],[x-size,y-size,z-size],[x-size,y+size,z-size],
      [x+size,y-size,z-size],[x-size,y+size,z-size],[x+size,y+size,z-size],
      [x-size,y+size,z+size],[x+size,y+size,z+size],[x+size,y+size,z-size],
      [x-size,y+size,z+size],[x+size,y+size,z-size],[x-size,y+size,z-size],
      [x-size,y-size,z-size],[x+size,y-size,z-size],[x+size,y-size,z+size],
      [x-size,y-size,z-size],[x+size,y-size,z+size],[x-size,y-size,z+size],
      [x+size,y-size,z+size],[x+size,y-size,z-size],[x+size,y+size,z-size],
      [x+size,y-size,z+size],[x+size,y+size,z-size],[x+size,y+size,z+size],
      [x-size,y-size,z-size],[x-size,y-size,z+size],[x-size,y+size,z+size],
      [x-size,y-size,z-size],[x-size,y+size,z+size],[x-size,y+size,z-size],
    ];
    verts.forEach(v => { positions.push(...v); colors.push(r, g, b); });
  });
  
  geometry.setAttribute('position', new THREE.Float32BufferAttribute(positions, 3));
  geometry.setAttribute('color', new THREE.Float32BufferAttribute(colors, 3));
  geometry.computeVertexNormals();
  
  return new THREE.Mesh(geometry, new THREE.MeshLambertMaterial({
    vertexColors: true,
    flatShading: true,
    wireframe: wireframe
  }));
}

function loadCreature(id) {
  if (model) scene.remove(model);
  parts = {};
  currentSpecies = id;
  
  const bundle = BUNDLES[id];
  if (!bundle) return;
  
  // Filter to valid parts only
  const validParts = {};
  for (const [k, v] of Object.entries(bundle)) {
    if (['head', 'hand', 'body', 'foot', 'tail', 'wing', 'eyes'].includes(k)) {
      validParts[k] = v;
    }
  }
  
  if (Object.keys(validParts).length === 0) return;
  
  model = new THREE.Group();
  let totalVoxels = 0;
  
  // Get species info
  const mapping = MAP[id] || {};
  const firstSprite = Object.values(mapping)[0] || '';
  const prefix = firstSprite.replace(/-(?:head|body|hand|foot|tail|wing|eyes)\.cub$/, '');
  const type = SPECIES_TYPE[prefix] || 'h';
  
  const scale = 0.5;
  
  // Get creature-specific data or defaults
  let cdata;
  if (CREATURE_DATA[prefix]) {
    cdata = CREATURE_DATA[prefix];
  } else if (type === 'q') {
    cdata = DEFAULT_QUADRUPED;
  } else if (type === 'f') {
    cdata = DEFAULT_FLYING;
  } else {
    cdata = DEFAULT_HUMANOID;
  }
  
  const groundOffset = (cdata.groundY || 10) * scale;
  
  if (type === 'q') {
    // QUADRUPED assembly - positions from CREATURE_DATA
    
    if (validParts.head) {
      const pos = cdata.head || DEFAULT_QUADRUPED.head;
      const mesh = createVoxelMesh(validParts.head.voxels, validParts.head.dims, scale);
      mesh.position.set(pos.x * scale, pos.y * scale, pos.z * scale);
      if (cdata.headScale) mesh.scale.multiplyScalar(cdata.headScale);
      parts.head = mesh;
      model.add(mesh);
      totalVoxels += validParts.head.voxels.length;
    }
    
    if (validParts.body) {
      const pos = cdata.body || DEFAULT_QUADRUPED.body;
      const mesh = createVoxelMesh(validParts.body.voxels, validParts.body.dims, scale);
      mesh.position.set(pos.x * scale, pos.y * scale, pos.z * scale);
      if (cdata.chestScale) mesh.scale.multiplyScalar(cdata.chestScale);
      parts.body = mesh;
      model.add(mesh);
      totalVoxels += validParts.body.voxels.length;
    }
    
    // Front legs (use "hand" sprite, or "foot" if no hand)
    const frontSprite = validParts.hand || validParts.foot;
    const handPos = cdata.hand || DEFAULT_QUADRUPED.hand;
    if (frontSprite) {
      // Left front leg (negate X)
      const lMesh = createVoxelMesh(frontSprite.voxels, frontSprite.dims, scale);
      lMesh.position.set(-handPos.x * scale, handPos.y * scale, handPos.z * scale);
      if (cdata.handsScale) lMesh.scale.multiplyScalar(cdata.handsScale);
      parts.frontLeft = lMesh;
      model.add(lMesh);
      
      // Right front leg
      const rMesh = createVoxelMesh(frontSprite.voxels, frontSprite.dims, scale);
      rMesh.position.set(handPos.x * scale, handPos.y * scale, handPos.z * scale);
      rMesh.scale.x = -1;
      if (cdata.handsScale) rMesh.scale.multiplyScalar(cdata.handsScale);
      parts.frontRight = rMesh;
      model.add(rMesh);
      
      totalVoxels += frontSprite.voxels.length * 2;
    }
    
    // Back legs (use "foot" sprite)
    const footPos = cdata.foot || DEFAULT_QUADRUPED.foot;
    if (validParts.foot) {
      // Left back leg (negate X)
      const lMesh = createVoxelMesh(validParts.foot.voxels, validParts.foot.dims, scale);
      lMesh.position.set(-footPos.x * scale, footPos.y * scale, footPos.z * scale);
      if (cdata.feetScale) lMesh.scale.multiplyScalar(cdata.feetScale);
      parts.backLeft = lMesh;
      model.add(lMesh);
      
      // Right back leg
      const rMesh = createVoxelMesh(validParts.foot.voxels, validParts.foot.dims, scale);
      rMesh.position.set(footPos.x * scale, footPos.y * scale, footPos.z * scale);
      rMesh.scale.x = -1;
      if (cdata.feetScale) rMesh.scale.multiplyScalar(cdata.feetScale);
      parts.backRight = rMesh;
      model.add(rMesh);
      
      totalVoxels += validParts.foot.voxels.length * 2;
    }
    
    if (validParts.tail && cdata.tail) {
      const pos = cdata.tail;
      const mesh = createVoxelMesh(validParts.tail.voxels, validParts.tail.dims, scale);
      mesh.position.set(pos.x * scale, pos.y * scale, pos.z * scale);
      parts.tail = mesh;
      model.add(mesh);
      totalVoxels += validParts.tail.voxels.length;
    }
    
  } else if (type === 'f') {
    // FLYING assembly
    
    if (validParts.head) {
      const pos = cdata.head || DEFAULT_FLYING.head;
      const mesh = createVoxelMesh(validParts.head.voxels, validParts.head.dims, scale);
      mesh.position.set(pos.x * scale, pos.y * scale, pos.z * scale);
      parts.head = mesh;
      model.add(mesh);
      totalVoxels += validParts.head.voxels.length;
    }
    
    if (validParts.body) {
      const pos = cdata.body || DEFAULT_FLYING.body;
      const mesh = createVoxelMesh(validParts.body.voxels, validParts.body.dims, scale);
      mesh.position.set(pos.x * scale, pos.y * scale, pos.z * scale);
      if (cdata.chestRotation) mesh.rotation.x = cdata.chestRotation * Math.PI / 180;
      parts.body = mesh;
      model.add(mesh);
      totalVoxels += validParts.body.voxels.length;
    }
    
    // Wings (use "hand" or "wing" sprite)
    const wingSprite = validParts.wing || validParts.hand;
    const wingPos = cdata.wing || DEFAULT_FLYING.wing;
    if (wingSprite) {
      const lMesh = createVoxelMesh(wingSprite.voxels, wingSprite.dims, scale);
      lMesh.position.set(-wingPos.x * scale, wingPos.y * scale, wingPos.z * scale);
      if (cdata.wingsRotation) lMesh.rotation.z = cdata.wingsRotation * Math.PI / 180;
      parts.leftWing = lMesh;
      model.add(lMesh);
      
      const rMesh = createVoxelMesh(wingSprite.voxels, wingSprite.dims, scale);
      rMesh.position.set(wingPos.x * scale, wingPos.y * scale, wingPos.z * scale);
      rMesh.scale.x = -1;
      if (cdata.wingsRotation) rMesh.rotation.z = -cdata.wingsRotation * Math.PI / 180;
      parts.rightWing = rMesh;
      model.add(rMesh);
      
      totalVoxels += wingSprite.voxels.length * 2;
    }
    
    // Feet
    const footPos = cdata.foot || DEFAULT_FLYING.foot;
    if (validParts.foot) {
      const lMesh = createVoxelMesh(validParts.foot.voxels, validParts.foot.dims, scale);
      lMesh.position.set(-footPos.x * scale, footPos.y * scale, footPos.z * scale);
      parts.leftFoot = lMesh;
      model.add(lMesh);
      
      const rMesh = createVoxelMesh(validParts.foot.voxels, validParts.foot.dims, scale);
      rMesh.position.set(footPos.x * scale, footPos.y * scale, footPos.z * scale);
      rMesh.scale.x = -1;
      parts.rightFoot = rMesh;
      model.add(rMesh);
      
      totalVoxels += validParts.foot.voxels.length * 2;
    }
    
  } else {
    // HUMANOID assembly - using 2019 source positions
    
    if (validParts.head) {
      const pos = cdata.head || DEFAULT_HUMANOID.head;
      const mesh = createVoxelMesh(validParts.head.voxels, validParts.head.dims, scale);
      mesh.position.set(pos.x * scale, pos.y * scale, pos.z * scale);
      parts.head = mesh;
      model.add(mesh);
      totalVoxels += validParts.head.voxels.length;
    }
    
    if (validParts.body) {
      const pos = cdata.body || DEFAULT_HUMANOID.body;
      const mesh = createVoxelMesh(validParts.body.voxels, validParts.body.dims, scale);
      mesh.position.set(pos.x * scale, pos.y * scale, pos.z * scale);
      parts.body = mesh;
      model.add(mesh);
      totalVoxels += validParts.body.voxels.length;
    }
    
    // Hands
    const handPos = cdata.hand || DEFAULT_HUMANOID.hand;
    if (validParts.hand) {
      // Left hand (negate X)
      const lMesh = createVoxelMesh(validParts.hand.voxels, validParts.hand.dims, scale);
      lMesh.position.set(-handPos.x * scale, handPos.y * scale, handPos.z * scale);
      parts.leftHand = lMesh;
      model.add(lMesh);
      
      // Right hand (mirrored)
      const rMesh = createVoxelMesh(validParts.hand.voxels, validParts.hand.dims, scale);
      rMesh.position.set(handPos.x * scale, handPos.y * scale, handPos.z * scale);
      rMesh.scale.x = -1;
      parts.rightHand = rMesh;
      model.add(rMesh);
      
      totalVoxels += validParts.hand.voxels.length * 2;
    }
    
    // Feet
    const footPos = cdata.foot || DEFAULT_HUMANOID.foot;
    if (validParts.foot) {
      // Left foot (negate X)
      const lMesh = createVoxelMesh(validParts.foot.voxels, validParts.foot.dims, scale);
      lMesh.position.set(-footPos.x * scale, footPos.y * scale, footPos.z * scale);
      parts.leftFoot = lMesh;
      model.add(lMesh);
      
      // Right foot (mirrored)
      const rMesh = createVoxelMesh(validParts.foot.voxels, validParts.foot.dims, scale);
      rMesh.position.set(footPos.x * scale, footPos.y * scale, footPos.z * scale);
      rMesh.scale.x = -1;
      parts.rightFoot = rMesh;
      model.add(rMesh);
      
      totalVoxels += validParts.foot.voxels.length * 2;
    }
    
    // Tail
    if (validParts.tail) {
      const mesh = createVoxelMesh(validParts.tail.voxels, validParts.tail.dims, scale);
      mesh.position.set(0, -6 * scale, -8 * scale);
      parts.tail = mesh;
      model.add(mesh);
      totalVoxels += validParts.tail.voxels.length;
    }
  }
  
  // Position model so feet touch ground (Y=0)
  model.position.y = groundOffset;
  
  scene.add(model);
  
  // Update UI
  document.getElementById('info-species').textContent = prefix || 'Unknown';
  document.getElementById('info-id').textContent = id;
  document.getElementById('info-type').textContent = { q: 'Quadruped', h: 'Humanoid', f: 'Flying' }[type] || 'Unknown';
  document.getElementById('info-voxels').textContent = totalVoxels.toLocaleString();
  
  // Update parts list
  const partsList = document.getElementById('parts-list');
  partsList.innerHTML = '';
  for (const [name, mesh] of Object.entries(parts)) {
    const item = document.createElement('div');
    item.className = 'part-item';
    item.innerHTML = `
      <input type="checkbox" checked onchange="togglePart('${name}', this.checked)">
      <span class="part-name">${name}</span>
    `;
    partsList.appendChild(item);
  }
  
  // Update active state in list
  document.querySelectorAll('.species-item').forEach(el => {
    el.classList.toggle('active', el.dataset.id === id);
  });
}

function togglePart(name, visible) {
  if (parts[name]) parts[name].visible = visible;
}

function resetView() {
  camera.position.set(20, 15, 20);
  camera.lookAt(0, 5, 0);
  if (model) model.rotation.set(0, 0, 0);
}

function toggleWireframe() {
  wireframe = !wireframe;
  Object.values(parts).forEach(mesh => {
    mesh.material.wireframe = wireframe;
  });
}

function toggleRotate() {
  autoRotate = !autoRotate;
  document.getElementById('btn-rotate').classList.toggle('active', autoRotate);
}

// ==========================================
// SPECIES LIST
// ==========================================

function buildSpeciesList() {
  const list = document.getElementById('species-list');
  list.innerHTML = '';
  
  const sortedIds = Object.keys(BUNDLES)
    .filter(id => {
      const bundle = BUNDLES[id];
      return Object.keys(bundle).some(k => ['head', 'hand', 'body', 'foot', 'tail', 'wing'].includes(k));
    })
    .sort((a, b) => parseInt(a) - parseInt(b));
  
  sortedIds.forEach(id => {
    const mapping = MAP[id] || {};
    const sprite = Object.values(mapping)[0] || '';
    const name = sprite.replace(/-(?:head|body|hand|foot|tail|wing|eyes)\.cub$/, '').replace(/-/g, ' ');
    const type = SPECIES_TYPE[name.replace(/ /g, '-')] || 'h';
    
    const item = document.createElement('div');
    item.className = 'species-item';
    item.dataset.id = id;
    item.innerHTML = `
      <span class="species-name">${name || 'Species ' + id}</span>
      <span class="species-id">#${id}</span>
      <span class="species-type ${type}">${type.toUpperCase()}</span>
    `;
    item.onclick = () => loadCreature(id);
    list.appendChild(item);
  });
}

// Search functionality
document.getElementById('species-search').addEventListener('input', e => {
  const query = e.target.value.toLowerCase();
  document.querySelectorAll('.species-item').forEach(item => {
    const name = item.querySelector('.species-name').textContent.toLowerCase();
    item.style.display = name.includes(query) ? 'flex' : 'none';
  });
});

// ==========================================
// NAVIGATION
// ==========================================

function initNavigation() {
  document.querySelectorAll('.nav-link').forEach(link => {
    link.addEventListener('click', e => {
      e.preventDefault();
      const page = link.dataset.page;
      
      // Update nav links
      document.querySelectorAll('.nav-link').forEach(l => l.classList.remove('active'));
      link.classList.add('active');
      
      // Update pages
      document.querySelectorAll('.page').forEach(p => p.classList.remove('active'));
      document.getElementById('page-' + page).classList.add('active');
    });
  });
}

// ==========================================
// INIT
// ==========================================

async function init() {
  initNavigation();
  initViewer();
  
  // Set up seed input listeners
  ['body', 'detail', 'origin'].forEach(type => {
    const input = document.getElementById('seed-' + type);
    if (input) {
      input.addEventListener('input', updateSeeds);
      input.addEventListener('change', updateSeeds);
    }
  });
  
  updateSeeds();
  
  // Load data
  try {
    // Determine base path for sprite files
    const basePath = window.location.pathname.includes('/pwa/') ? '../sprites/' : 'sprites/';
    
    document.getElementById('loading-text').textContent = 'Loading creature mapping...';
    const mapRes = await fetch(basePath + 'creature-sprites.json');
    MAP = await mapRes.json();
    
    document.getElementById('loading-text').textContent = 'Loading sprite data (~11 MB)...';
    const bundleRes = await fetch(basePath + 'creature-bundles.json');
    BUNDLES = await bundleRes.json();
    
    console.log('Loaded', Object.keys(BUNDLES).length, 'creatures');
  } catch (e) {
    document.getElementById('loading-text').textContent = 'Error loading data: ' + e.message;
    console.error('Failed to load data:', e);
    return;
  }
  
  buildSpeciesList();
  
  // Load first creature with multiple parts
  const firstGood = Object.keys(BUNDLES).find(id => {
    const b = BUNDLES[id];
    return Object.keys(b).filter(k => ['head', 'hand', 'body', 'foot'].includes(k)).length >= 2;
  });
  
  if (firstGood) loadCreature(firstGood);
  
  document.getElementById('loading').style.display = 'none';
}

// Start
init();
