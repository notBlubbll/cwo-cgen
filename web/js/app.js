// Omega Creature Viewer
let scene, camera, renderer, model;
let wireframe = false, autoRotate = true;
let BUNDLES = {}, MAP = {}, NAMES = {};
let currentSpecies = null;

// Extract name from first part filename (e.g. "bat-head.cub" -> "Bat")
function extractName(parts) {
  for (const [key, file] of Object.entries(parts)) {
    if (typeof file === 'string') {
      const match = file.match(/^([a-z-]+)-(?:head|body|hand|foot|wing|tail)/i);
      if (match) return match[1].replace(/-/g, ' ').replace(/\b\w/g, c => c.toUpperCase());
    }
  }
  return null;
}

// Species classification by name
function getType(name) {
  const n = (name || '').toLowerCase();
  const humanoids = ['skeleton', 'zombie', 'gnobold', 'golem', 'cyclops', 'yeti', 'werewolf', 'gnoll', 'minotaur', 'mole', 'angel', 'vampire', 'lich', 'imp', 'insectoid', 'wizard', 'witch', 'jester', 'merman', 'mermaid', 'anubis', 'djinn'];
  const flying = ['bat', 'crow', 'chicken', 'seagull', 'parrot', 'peacock', 'flamingo', 'penguin', 'fly', 'ostrich', 'owl', 'bee', 'mosquito', 'firefly', 'hornet', 'bumblebee'];
  if (humanoids.some(h => n.includes(h))) return 'Humanoid';
  if (flying.some(f => n.includes(f))) return 'Flying';
  return 'Quadruped';
}

function initViewer() {
  const canvas = document.getElementById('viewer-canvas');
  scene = new THREE.Scene();
  camera = new THREE.PerspectiveCamera(45, canvas.clientWidth / canvas.clientHeight, 0.1, 1000);
  camera.position.set(0, 10, 50);
  renderer = new THREE.WebGLRenderer({ canvas, antialias: true, alpha: true });
  renderer.setSize(canvas.clientWidth, canvas.clientHeight);
  renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
  
  scene.add(new THREE.HemisphereLight(0x8899bb, 0x445566, 0.6));
  const sun = new THREE.DirectionalLight(0xffeedd, 0.8);
  sun.position.set(5, 10, 5);
  scene.add(sun);
  scene.add(new THREE.GridHelper(60, 30, 0x444455, 0x333344));
  
  model = new THREE.Group();
  scene.add(model);
  
  // Mouse/touch controls
  let isDragging = false, startX = 0, startY = 0;
  const onStart = (x, y) => { isDragging = true; startX = x; startY = y; };
  const onMove = (x, y) => { if (!isDragging) return; model.rotation.y += (x - startX) * 0.01; model.rotation.x += (y - startY) * 0.01; startX = x; startY = y; };
  const onEnd = () => isDragging = false;
  
  canvas.addEventListener('mousedown', e => onStart(e.clientX, e.clientY));
  canvas.addEventListener('mousemove', e => onMove(e.clientX, e.clientY));
  canvas.addEventListener('mouseup', onEnd);
  canvas.addEventListener('mouseleave', onEnd);
  canvas.addEventListener('touchstart', e => { if (e.touches.length === 1) onStart(e.touches[0].clientX, e.touches[0].clientY); }, { passive: true });
  canvas.addEventListener('touchmove', e => { if (e.touches.length === 1) onMove(e.touches[0].clientX, e.touches[0].clientY); }, { passive: true });
  canvas.addEventListener('touchend', onEnd);
  canvas.addEventListener('wheel', e => { camera.position.z = Math.max(10, Math.min(150, camera.position.z + e.deltaY * 0.1)); });
  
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

function resetView() { if (model) model.rotation.set(0, 0, 0); camera.position.set(0, 10, 50); }
function toggleWireframe() { wireframe = !wireframe; model.traverse(c => { if (c.isMesh) c.material.wireframe = wireframe; }); }
function toggleRotate() { autoRotate = !autoRotate; document.getElementById('btn-rotate').classList.toggle('active', autoRotate); }
function togglePanel() {
  const body = document.getElementById('controls-body');
  const btn = document.getElementById('panel-toggle');
  body.classList.toggle('collapsed');
  btn.textContent = body.classList.contains('collapsed') ? '▼' : '▲';
}
function randomSeed(type) {
  document.getElementById('seed-' + type).value = '0x' + Math.floor(Math.random() * 0xFFFFFFFF).toString(16).toUpperCase().padStart(8, '0');
}

function loadCreature(id) {
  currentSpecies = id;
  const bundle = BUNDLES[id];
  if (!bundle) return;
  
  while (model.children.length) model.remove(model.children[0]);
  
  const name = NAMES[id] || `Species ${id}`;
  const type = getType(name);
  let totalVoxels = 0;
  const activeParts = { head: false, body: false, lhand: false, rhand: false, lfoot: false, rfoot: false, wings: false, tail: false };
  
  // Position presets by creature type
  const isQuad = type === 'Quadruped';
  const isFlying = type === 'Flying';
  
  // Only use standard parts, ignore variant parts (partXX)
  const validParts = ['head', 'body', 'hand', 'foot', 'wing', 'tail'];
  
  for (const [partKey, partData] of Object.entries(bundle)) {
    if (!validParts.includes(partKey)) continue;
    if (!partData.voxels || !partData.dims) continue;
    const mesh = createVoxelMesh(partData.voxels, partData.dims);
    if (!mesh) continue;
    totalVoxels += partData.voxels.length;
    
    let pos = { x: 0, y: 0, z: 0 };
    
    if (isQuad) {
      // Quadruped: head front, body center, legs at corners
      if (partKey === 'head') { pos = { x: 0, y: 5, z: 15 }; activeParts.head = true; }
      else if (partKey === 'body') { pos = { x: 0, y: 0, z: 0 }; activeParts.body = true; }
      else if (partKey === 'hand') { pos = { x: 4, y: -8, z: 8 }; activeParts.lhand = activeParts.rhand = true; }
      else if (partKey === 'foot') { pos = { x: 4, y: -8, z: -8 }; activeParts.lfoot = activeParts.rfoot = true; }
      else if (partKey === 'tail') { pos = { x: 0, y: 2, z: -12 }; activeParts.tail = true; }
    } else if (isFlying) {
      // Flying: compact body, wings spread
      if (partKey === 'head') { pos = { x: 0, y: 2, z: 6 }; activeParts.head = true; }
      else if (partKey === 'body') { pos = { x: 0, y: 0, z: 0 }; activeParts.body = true; }
      else if (partKey === 'wing') { pos = { x: 8, y: 2, z: -3 }; activeParts.wings = true; }
      else if (partKey === 'foot') { pos = { x: 3, y: -6, z: -3 }; activeParts.lfoot = activeParts.rfoot = true; }
      else if (partKey === 'tail') { pos = { x: 0, y: 0, z: -8 }; activeParts.tail = true; }
    } else {
      // Humanoid: head on top, arms to sides, legs below
      if (partKey === 'head') { pos = { x: 0, y: 12, z: 0 }; activeParts.head = true; }
      else if (partKey === 'body') { pos = { x: 0, y: 0, z: 0 }; activeParts.body = true; }
      else if (partKey === 'hand') { pos = { x: 8, y: 4, z: 0 }; activeParts.lhand = activeParts.rhand = true; }
      else if (partKey === 'foot') { pos = { x: 3, y: -14, z: 0 }; activeParts.lfoot = activeParts.rfoot = true; }
      else if (partKey === 'wing') { pos = { x: 6, y: 6, z: -3 }; activeParts.wings = true; }
      else if (partKey === 'tail') { pos = { x: 0, y: -6, z: -5 }; activeParts.tail = true; }
    }
    
    if (['hand', 'foot', 'wing'].includes(partKey)) {
      // Left side
      const left = mesh.clone();
      left.position.set(-pos.x, pos.y, pos.z);
      left.scale.x = -1; // Mirror geometry
      model.add(left);
      // Right side
      const right = mesh.clone();
      right.position.set(pos.x, pos.y, pos.z);
      model.add(right);
    } else {
      mesh.position.set(pos.x, pos.y, pos.z);
      model.add(mesh);
    }
  }
  
  // Place model on grid (feet touching Y=0)
  const box = new THREE.Box3().setFromObject(model);
  model.position.y = -box.min.y;
  
  updateInfo(name, type, totalVoxels, activeParts);
}

function createVoxelMesh(voxels, dims) {
  if (!voxels || !dims || !Array.isArray(voxels)) return null;
  const [sizeX, sizeY, sizeZ] = dims;
  const positions = [], colors = [];
  
  for (const v of voxels) {
    if (!v || typeof v !== 'object') continue;
    // CW coords: x=right, y=up, z=forward
    const x = (v.x || 0) - sizeX / 2;
    const y = (v.y || 0) - sizeY / 2;
    const z = (v.z || 0) - sizeZ / 2;
    const c = v.c || 0;
    // Convert 24-bit RGB color to 0-1 range
    const r = ((c >> 16) & 0xFF) / 255;
    const g = ((c >> 8) & 0xFF) / 255;
    const b = (c & 0xFF) / 255;
    addCube(positions, colors, x, y, z, r, g, b);
  }
  
  if (positions.length === 0) return null;
  const geo = new THREE.BufferGeometry();
  geo.setAttribute('position', new THREE.Float32BufferAttribute(positions, 3));
  geo.setAttribute('color', new THREE.Float32BufferAttribute(colors, 3));
  geo.computeVertexNormals();
  return new THREE.Mesh(geo, new THREE.MeshLambertMaterial({ vertexColors: true, wireframe }));
}

function addCube(pos, col, x, y, z, r, g, b) {
  const s = 0.5;
  const faces = [[[-s,-s,s],[s,-s,s],[s,s,s],[-s,s,s]], [[s,-s,-s],[-s,-s,-s],[-s,s,-s],[s,s,-s]], [[-s,s,-s],[-s,s,s],[s,s,s],[s,s,-s]], [[-s,-s,-s],[s,-s,-s],[s,-s,s],[-s,-s,s]], [[s,-s,-s],[s,s,-s],[s,s,s],[s,-s,s]], [[-s,-s,s],[-s,s,s],[-s,s,-s],[-s,-s,-s]]];
  for (const f of faces) for (const v of [f[0], f[1], f[2], f[0], f[2], f[3]]) { pos.push(x + v[0], y + v[1], z + v[2]); col.push(r, g, b); }
}

function updateInfo(name, type, voxels, parts) {
  document.getElementById('info-type').textContent = type;
  document.getElementById('info-voxels').textContent = Math.round(voxels).toLocaleString();
  document.getElementById('stat-species').textContent = name;
  
  const badges = document.getElementById('part-badges');
  badges.innerHTML = '';
  [['head','Head'],['body','Body'],['lhand','L.Hand'],['rhand','R.Hand'],['lfoot','L.Foot'],['rfoot','R.Foot'],['wings','Wings'],['tail','Tail']].forEach(([k,l]) => {
    const b = document.createElement('span');
    b.className = 'part-badge' + (parts[k] ? ' active' : '');
    b.textContent = l;
    badges.appendChild(b);
  });
}

function populateDropdown() {
  const select = document.getElementById('creature-select');
  const entries = Object.keys(BUNDLES).map(id => ({ id, name: NAMES[id] || `Species ${id}` })).sort((a, b) => a.name.localeCompare(b.name));
  entries.forEach(({ id, name }) => {
    const opt = document.createElement('option');
    opt.value = id;
    opt.textContent = name;
    select.appendChild(opt);
  });
  select.addEventListener('change', () => loadCreature(select.value));
}

function initNavigation() {
  document.querySelectorAll('.nav-tab').forEach(tab => {
    tab.addEventListener('click', e => {
      e.preventDefault();
      document.querySelectorAll('.nav-tab').forEach(t => t.classList.remove('active'));
      tab.classList.add('active');
      document.querySelectorAll('.page').forEach(p => p.classList.remove('active'));
      document.getElementById('page-' + tab.dataset.page).classList.add('active');
    });
  });
}

async function init() {
  initNavigation();
  initViewer();
  
  try {
    const basePath = 'sprites/';
    document.getElementById('loading-text').textContent = 'Loading creature data...';
    const mapRes = await fetch(basePath + 'creature-sprites.json');
    MAP = await mapRes.json();
    
    // Build name lookup from MAP
    for (const [id, parts] of Object.entries(MAP)) {
      const name = extractName(parts);
      if (name) NAMES[id] = name;
    }
    
    document.getElementById('loading-text').textContent = 'Loading sprites (~11 MB)...';
    const bundleRes = await fetch(basePath + 'creature-bundles.json');
    BUNDLES = await bundleRes.json();
    
    console.log('Loaded', Object.keys(BUNDLES).length, 'creatures');
  } catch (e) {
    document.getElementById('loading-text').textContent = 'Error: ' + e.message;
    return;
  }
  
  populateDropdown();
  const first = Object.keys(BUNDLES).sort((a, b) => (NAMES[a] || '').localeCompare(NAMES[b] || ''))[0];
  if (first) { document.getElementById('creature-select').value = first; loadCreature(first); }
  document.getElementById('loading').classList.add('hidden');
}

init();
