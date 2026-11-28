// Omega Creature Viewer
// ======================

let scene, camera, renderer, model, parts = {};
let wireframe = false, autoRotate = true;
let BUNDLES = {}, MAP = {};
let currentSpecies = null;

// Species type classification
const SPECIES_TYPE = {
  'skeleton': 'h', 'zombie': 'h', 'gnobold': 'h', 'golem': 'h', 'cyclops': 'h',
  'yeti': 'h', 'werewolf': 'h', 'gnoll': 'h', 'minotaur': 'h', 'mole': 'h',
  'angel': 'h', 'vampire': 'h', 'lich': 'h', 'imp': 'h', 'insectoid': 'h',
  'wolf': 'q', 'cat': 'q', 'panther': 'q', 'lion': 'q', 'collie': 'q',
  'dog': 'q', 'alpaca': 'q', 'pig': 'q', 'sheep': 'q', 'cow': 'q',
  'turtle': 'q', 'bunny': 'q', 'frog': 'q', 'mammoth': 'q', 'elephant': 'q',
  'crocodile': 'q', 'rhino': 'q', 'camel': 'q', 'moose': 'q', 'pony': 'q',
  'raccoon': 'q', 'koala': 'q', 'beaver': 'q', 'giraffe': 'q', 'hyena': 'q',
  'monkey': 'q', 'snail': 'q',
  'bat': 'f', 'crow': 'f', 'chicken': 'f', 'seagull': 'f', 'parrot': 'f',
  'peacock': 'f', 'flamingo': 'f', 'penguin': 'f', 'fly': 'f', 'ostrich': 'f',
};

// Part positions from source (converted to Three.js coords)
const CREATURE_DATA = {
  'wolf': {
    head: { x: 0, y: -1, z: 11 }, body: { x: 0, y: -3.5, z: 0 },
    hand: { x: 3, y: -7.5, z: 3 }, foot: { x: 3, y: -7.5, z: -4.1 },
    tail: { x: 0, y: -1, z: -5.5 }, groundY: 7.5,
  },
  'mammoth': {
    head: { x: 0, y: 2, z: 9 }, body: { x: 0, y: 1, z: 0 },
    hand: { x: 3, y: -4.1, z: 3 }, foot: { x: 2.9, y: -4.1, z: -3 },
    groundY: 4.1, headScale: 0.4, chestScale: 0.7, handsScale: 0.5, feetScale: 0.5,
  },
  'elephant': {
    head: { x: 0, y: 0.5, z: 9.5 }, body: { x: 0, y: 1, z: 0 },
    hand: { x: 2.5, y: -4, z: 2 }, foot: { x: 2.5, y: -4, z: -3 }, groundY: 4,
  },
  'skeleton': {
    head: { x: 0, y: 5, z: 0.5 }, body: { x: 0, y: -5, z: 0 },
    hand: { x: 6, y: 0, z: 0 }, foot: { x: 3, y: -10.5, z: 1 }, groundY: 10.5,
  },
  'bat': {
    head: { x: 0, y: 0, z: 2 }, body: { x: 0, y: 0, z: 0 },
    wing: { x: 3, y: 0, z: -5 }, foot: { x: 3, y: -10, z: -4 },
    groundY: 10, chestRotation: -45, wingsRotation: 45,
  },
};

const DEFAULT_HUMANOID = {
  head: { x: 0, y: 5, z: 0.5 }, body: { x: 0, y: -5, z: 0 },
  hand: { x: 6, y: 0, z: 0 }, foot: { x: 3, y: -10.5, z: 1 }, groundY: 10.5,
};
const DEFAULT_QUADRUPED = {
  head: { x: 0, y: 0, z: 8 }, body: { x: 0, y: -2, z: 0 },
  hand: { x: 2.5, y: -5, z: 2.5 }, foot: { x: 2.5, y: -5, z: -2.5 }, groundY: 5,
};

// Part index mapping
const PART_INDICES = { 0: 'head', 2: 'hand', 3: 'hand', 6: 'body', 8: 'foot', 9: 'foot', 10: 'wing', 11: 'wing', 12: 'tail' };
const PART_NAMES = ['Head', 'Body', 'L.Hand', 'R.Hand', 'L.Foot', 'R.Foot', 'Wings', 'Tail'];

// ======================
// THREE.JS VIEWER
// ======================

function initViewer() {
  const canvas = document.getElementById('viewer-canvas');
  scene = new THREE.Scene();
  
  camera = new THREE.PerspectiveCamera(45, canvas.clientWidth / canvas.clientHeight, 0.1, 1000);
  camera.position.set(0, 10, 50);
  
  renderer = new THREE.WebGLRenderer({ canvas, antialias: true, alpha: true });
  renderer.setSize(canvas.clientWidth, canvas.clientHeight);
  renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
  
  // Lighting
  scene.add(new THREE.HemisphereLight(0x8899bb, 0x445566, 0.6));
  const sun = new THREE.DirectionalLight(0xffeedd, 0.8);
  sun.position.set(5, 10, 5);
  scene.add(sun);
  scene.add(new THREE.DirectionalLight(0x99bbff, 0.3).translateX(-5));
  
  // Grid
  const grid = new THREE.GridHelper(60, 30, 0x444455, 0x333344);
  grid.position.y = 0;
  scene.add(grid);
  
  // Model group
  model = new THREE.Group();
  scene.add(model);
  
  // Controls
  let isDragging = false, prevX = 0, prevY = 0;
  canvas.addEventListener('mousedown', e => { isDragging = true; prevX = e.clientX; prevY = e.clientY; });
  canvas.addEventListener('mousemove', e => {
    if (!isDragging) return;
    model.rotation.y += (e.clientX - prevX) * 0.01;
    model.rotation.x += (e.clientY - prevY) * 0.01;
    prevX = e.clientX; prevY = e.clientY;
  });
  canvas.addEventListener('mouseup', () => isDragging = false);
  canvas.addEventListener('mouseleave', () => isDragging = false);
  canvas.addEventListener('wheel', e => {
    camera.position.z = Math.max(10, Math.min(150, camera.position.z + e.deltaY * 0.1));
  });
  
  // Resize
  window.addEventListener('resize', () => {
    camera.aspect = canvas.clientWidth / canvas.clientHeight;
    camera.updateProjectionMatrix();
    renderer.setSize(canvas.clientWidth, canvas.clientHeight);
  });
  
  animate();
}

function animate() {
  requestAnimationFrame(animate);
  if (autoRotate && model) model.rotation.y += 0.005;
  renderer.render(scene, camera);
}

function resetView() {
  if (model) { model.rotation.set(0, 0, 0); }
  camera.position.set(0, 10, 50);
}

function toggleWireframe() {
  wireframe = !wireframe;
  model.traverse(c => { if (c.isMesh) c.material.wireframe = wireframe; });
}

function toggleRotate() {
  autoRotate = !autoRotate;
  document.getElementById('btn-rotate').classList.toggle('active', autoRotate);
}

// ======================
// CREATURE LOADING
// ======================

function loadCreature(id) {
  currentSpecies = id;
  const bundle = BUNDLES[id];
  if (!bundle) return;
  
  // Clear old parts
  while (model.children.length) model.remove(model.children[0]);
  parts = {};
  
  const name = id.replace(/-/g, ' ').replace(/\b\w/g, c => c.toUpperCase());
  const data = CREATURE_DATA[id] || (SPECIES_TYPE[id] === 'h' ? DEFAULT_HUMANOID : DEFAULT_QUADRUPED);
  
  let totalVoxels = 0;
  const activeParts = { head: false, body: false, lhand: false, rhand: false, lfoot: false, rfoot: false, wings: false, tail: false };
  
  // Load each part
  for (const [partKey, partData] of Object.entries(bundle)) {
    if (!partData.voxels || !partData.dims) continue;
    
    const mesh = createVoxelMesh(partData.voxels, partData.dims);
    if (!mesh) continue;
    
    totalVoxels += partData.voxels.length / 4;
    
    // Position based on part type
    let pos = data.body || { x: 0, y: 0, z: 0 };
    let scale = 1;
    
    if (partKey === 'head') {
      pos = data.head || pos;
      scale = data.headScale || 1;
      activeParts.head = true;
    } else if (partKey === 'body') {
      pos = data.body || pos;
      scale = data.chestScale || 1;
      activeParts.body = true;
    } else if (partKey === 'hand') {
      pos = data.hand || pos;
      scale = data.handsScale || 1;
      activeParts.lhand = true;
      activeParts.rhand = true;
    } else if (partKey === 'foot') {
      pos = data.foot || pos;
      scale = data.feetScale || 1;
      activeParts.lfoot = true;
      activeParts.rfoot = true;
    } else if (partKey === 'wing') {
      pos = data.wing || { x: 3, y: 0, z: 0 };
      activeParts.wings = true;
    } else if (partKey === 'tail') {
      pos = data.tail || { x: 0, y: -5, z: 0 };
      activeParts.tail = true;
    }
    
    mesh.scale.setScalar(scale);
    
    // Add part (mirrored for hands/feet/wings)
    if (['hand', 'foot', 'wing'].includes(partKey)) {
      const left = mesh.clone();
      left.position.set(-pos.x, pos.y, pos.z);
      model.add(left);
      
      const right = mesh.clone();
      right.position.set(pos.x, pos.y, pos.z);
      model.add(right);
    } else {
      mesh.position.set(pos.x, pos.y, pos.z);
      model.add(mesh);
    }
  }
  
  // Center model
  if (data.groundY) model.position.y = -data.groundY + 5;
  
  // Update UI
  updateInfo(id, name, totalVoxels, activeParts);
}

function createVoxelMesh(voxels, dims) {
  if (!voxels || !dims) return null;
  
  const [sizeX, sizeZ, sizeY] = dims;
  const geometry = new THREE.BufferGeometry();
  const positions = [], colors = [];
  
  for (let i = 0; i < voxels.length; i += 4) {
    const x = voxels[i] - sizeX / 2;
    const z = voxels[i + 1] - sizeZ / 2;
    const y = voxels[i + 2] - sizeY / 2;
    const colorIdx = voxels[i + 3];
    
    const r = ((colorIdx >> 5) & 7) / 7;
    const g = ((colorIdx >> 2) & 7) / 7;
    const b = (colorIdx & 3) / 3;
    
    addCube(positions, colors, x, y, z, r, g, b);
  }
  
  geometry.setAttribute('position', new THREE.Float32BufferAttribute(positions, 3));
  geometry.setAttribute('color', new THREE.Float32BufferAttribute(colors, 3));
  geometry.computeVertexNormals();
  
  return new THREE.Mesh(geometry, new THREE.MeshLambertMaterial({ vertexColors: true, wireframe }));
}

function addCube(pos, col, x, y, z, r, g, b) {
  const s = 0.5;
  const faces = [
    [[-s,-s,s],[s,-s,s],[s,s,s],[-s,s,s]], [[s,-s,-s],[-s,-s,-s],[-s,s,-s],[s,s,-s]],
    [[-s,s,-s],[-s,s,s],[s,s,s],[s,s,-s]], [[-s,-s,-s],[s,-s,-s],[s,-s,s],[-s,-s,s]],
    [[s,-s,-s],[s,s,-s],[s,s,s],[s,-s,s]], [[-s,-s,s],[-s,s,s],[-s,s,-s],[-s,-s,-s]],
  ];
  for (const f of faces) {
    for (const v of [f[0], f[1], f[2], f[0], f[2], f[3]]) {
      pos.push(x + v[0], y + v[1], z + v[2]);
      col.push(r, g, b);
    }
  }
}

function updateInfo(id, name, voxels, activeParts) {
  const type = SPECIES_TYPE[id] === 'h' ? 'Humanoid' : SPECIES_TYPE[id] === 'q' ? 'Quadruped' : SPECIES_TYPE[id] === 'f' ? 'Flying' : 'Unknown';
  
  document.getElementById('info-id').textContent = id;
  document.getElementById('info-type').textContent = type;
  document.getElementById('info-voxels').textContent = voxels.toLocaleString();
  document.getElementById('stat-species').textContent = name;
  
  // Update part badges
  const badges = document.getElementById('part-badges');
  badges.innerHTML = '';
  const partList = [
    ['head', 'Head'], ['body', 'Body'], ['lhand', 'L.Hand'], ['rhand', 'R.Hand'],
    ['lfoot', 'L.Foot'], ['rfoot', 'R.Foot'], ['wings', 'Wings'], ['tail', 'Tail']
  ];
  for (const [key, label] of partList) {
    const badge = document.createElement('span');
    badge.className = 'part-badge' + (activeParts[key] ? ' active' : '');
    badge.textContent = label;
    badges.appendChild(badge);
  }
}

// ======================
// UI FUNCTIONS
// ======================

function populateDropdown() {
  const select = document.getElementById('creature-select');
  select.innerHTML = '';
  
  const sorted = Object.keys(BUNDLES).sort((a, b) => a.localeCompare(b));
  for (const id of sorted) {
    const opt = document.createElement('option');
    opt.value = id;
    opt.textContent = id.replace(/-/g, ' ').replace(/\b\w/g, c => c.toUpperCase());
    select.appendChild(opt);
  }
  
  select.addEventListener('change', () => loadCreature(select.value));
}

function randomSeed(type) {
  const val = '0x' + Math.floor(Math.random() * 0xFFFFFFFF).toString(16).toUpperCase().padStart(8, '0');
  document.getElementById('seed-' + type).value = val;
}

function togglePanel() {
  const content = document.getElementById('panel-content');
  const toggle = document.getElementById('panel-toggle');
  content.classList.toggle('collapsed');
  toggle.textContent = content.classList.contains('collapsed') ? '▲' : '▼';
}

function initNavigation() {
  document.querySelectorAll('.nav-tab').forEach(tab => {
    tab.addEventListener('click', e => {
      e.preventDefault();
      const page = tab.dataset.page;
      document.querySelectorAll('.nav-tab').forEach(t => t.classList.remove('active'));
      tab.classList.add('active');
      document.querySelectorAll('.page').forEach(p => p.classList.remove('active'));
      document.getElementById('page-' + page).classList.add('active');
    });
  });
}

// ======================
// INIT
// ======================

async function init() {
  initNavigation();
  initViewer();
  
  try {
    const basePath = window.location.pathname.includes('/pwa/') ? '../sprites/' : 'sprites/';
    
    document.getElementById('loading-text').textContent = 'Loading creature data...';
    const mapRes = await fetch(basePath + 'creature-sprites.json');
    MAP = await mapRes.json();
    
    document.getElementById('loading-text').textContent = 'Loading sprites (~11 MB)...';
    const bundleRes = await fetch(basePath + 'creature-bundles.json');
    BUNDLES = await bundleRes.json();
    
    console.log('Loaded', Object.keys(BUNDLES).length, 'creatures');
  } catch (e) {
    document.getElementById('loading-text').textContent = 'Error: ' + e.message;
    return;
  }
  
  populateDropdown();
  
  // Load first creature
  const first = Object.keys(BUNDLES).sort()[0];
  if (first) {
    document.getElementById('creature-select').value = first;
    loadCreature(first);
  }
  
  document.getElementById('loading').classList.add('hidden');
}

init();
