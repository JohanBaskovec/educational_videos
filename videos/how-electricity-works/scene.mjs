import * as THREE from '/node_modules/three/build/three.module.js';

const WIDTH = 1080;
const HEIGHT = 1920;
const DURATION = 20.0;

// ---------------------------------------------------------------------------
// Math & Easing Helpers
// ---------------------------------------------------------------------------
const clamp = (x, a, b) => Math.max(a, Math.min(b, x));
const lerp = (a, b, t) => a + (b - a) * t;
const smoothstep = (e0, e1, x) => {
  const t = clamp((x - e0) / (e1 - e0), 0, 1);
  return t * t * (3 - 2 * t);
};
const easeOutCubic = (x) => 1 - Math.pow(1 - clamp(x, 0, 1), 3);
const easeInOutCubic = (x) => {
  const t = clamp(x, 0, 1);
  return t < 0.5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2;
};

function seededRandom(seed) {
  let s = seed >>> 0;
  return () => {
    s = (s * 1664525 + 1013904223) >>> 0;
    return s / 4294967296;
  };
}

// ---------------------------------------------------------------------------
// Renderer, Scene, Camera & Procedural Studio Environment
// ---------------------------------------------------------------------------
const canvas = document.getElementById('gl-canvas');
const renderer = new THREE.WebGLRenderer({
  canvas,
  antialias: true,
  alpha: true,
  powerPreference: 'high-performance',
  preserveDrawingBuffer: true,
});
renderer.setPixelRatio(0.75);
renderer.setSize(WIDTH, HEIGHT, false);
renderer.toneMapping = THREE.ACESFilmicToneMapping;
renderer.toneMappingExposure = 1.15;
renderer.outputColorSpace = THREE.SRGBColorSpace;

const scene = new THREE.Scene();

const camera = new THREE.PerspectiveCamera(40, WIDTH / HEIGHT, 0.1, 100);
camera.position.set(0, 0.4, 9.0);
camera.lookAt(0, 0, 0);

// Procedural Studio PMREM Environment for crisp metallic copper/brass/glass reflections
function createStudioEnvMap() {
  const pmrem = new THREE.PMREMGenerator(renderer);
  const envScene = new THREE.Scene();
  envScene.background = new THREE.Color(0x0b1222);

  const panels = [
    { pos: [0, 8, 2], rot: [Math.PI / 2, 0, 0], scale: [12, 8, 1], color: 0xe6f2ff, intensity: 3.5 },
    { pos: [-8, 3, 4], rot: [0, Math.PI / 2, 0], scale: [10, 6, 1], color: 0x38bdf8, intensity: 2.8 },
    { pos: [8, 2, 3], rot: [0, -Math.PI / 2, 0], scale: [10, 6, 1], color: 0xffd6a5, intensity: 2.6 },
    { pos: [0, -6, 0], rot: [-Math.PI / 2, 0, 0], scale: [14, 14, 1], color: 0x162238, intensity: 1.0 },
  ];
  const planeGeo = new THREE.PlaneGeometry(1, 1);
  for (const p of panels) {
    const mat = new THREE.MeshBasicMaterial({ color: new THREE.Color(p.color).multiplyScalar(p.intensity), side: THREE.DoubleSide });
    const mesh = new THREE.Mesh(planeGeo, mat);
    mesh.position.set(...p.pos);
    mesh.rotation.set(...p.rot);
    mesh.scale.set(...p.scale);
    envScene.add(mesh);
  }
  const rt = pmrem.fromScene(envScene, 0.04);
  pmrem.dispose();
  return rt.texture;
}
scene.environment = createStudioEnvMap();

// Lights
const hemiLight = new THREE.HemisphereLight(0x8ec5fc, 0x0b1120, 0.9);
scene.add(hemiLight);

const keyLight = new THREE.DirectionalLight(0xfff5e4, 2.2);
keyLight.position.set(5, 8, 7);
scene.add(keyLight);

const rimLight = new THREE.DirectionalLight(0x38bdf8, 1.8);
rimLight.position.set(-7, 3, -4);
scene.add(rimLight);

const fillLight = new THREE.DirectionalLight(0x93c5fd, 0.7);
fillLight.position.set(0, -4, 6);
scene.add(fillLight);

// ---------------------------------------------------------------------------
// Procedural Soft Glow Sprite Texture
// ---------------------------------------------------------------------------
function makeGlowTexture(innerColor, midColor, outerColor) {
  const c = document.createElement('canvas');
  c.width = 256;
  c.height = 256;
  const ctx = c.getContext('2d');
  const g = ctx.createRadialGradient(128, 128, 0, 128, 128, 128);
  g.addColorStop(0.0, innerColor);
  g.addColorStop(0.22, midColor);
  g.addColorStop(0.55, outerColor);
  g.addColorStop(1.0, 'rgba(0,0,0,0)');
  ctx.fillStyle = g;
  ctx.fillRect(0, 0, 256, 256);
  const tex = new THREE.CanvasTexture(c);
  tex.colorSpace = THREE.SRGBColorSpace;
  return tex;
}

const cyanGlowTex = makeGlowTexture('rgba(235,252,255,1)', 'rgba(56,189,248,0.75)', 'rgba(14,165,233,0.16)');
const coralGlowTex = makeGlowTexture('rgba(255,230,235,0.95)', 'rgba(251,113,133,0.65)', 'rgba(244,63,94,0.12)');
const warmGlowTex = makeGlowTexture('rgba(255,252,230,1)', 'rgba(255,205,90,0.82)', 'rgba(255,130,20,0.18)');

// Helper: build a crisp glowing electron unit (sphere + additive halo)
const electronSphereGeo = new THREE.SphereGeometry(0.09, 20, 20);
const electronCoreMat = new THREE.MeshStandardMaterial({
  color: 0x7dd3fc,
  emissive: 0x0ea5e9,
  emissiveIntensity: 2.0,
  roughness: 0.18,
  metalness: 0.1,
});

function createElectronMesh(scale = 1.0) {
  const group = new THREE.Group();
  const core = new THREE.Mesh(electronSphereGeo, electronCoreMat);
  core.scale.setScalar(scale);
  group.add(core);

  const spriteMat = new THREE.SpriteMaterial({
    map: cyanGlowTex,
    transparent: true,
    blending: THREE.AdditiveBlending,
    depthWrite: false,
    opacity: 0.9,
  });
  const glow = new THREE.Sprite(spriteMat);
  glow.scale.setScalar(0.68 * scale);
  group.add(glow);
  group.userData = { core, glow, spriteMat };
  return group;
}

// Helper: canvas texture for crisp battery label (+ / -)
function createBatteryLabelTexture() {
  const c = document.createElement('canvas');
  c.width = 1024;
  c.height = 512;
  const ctx = c.getContext('2d');

  // Top metallic copper-gold band (Duracell-style iconic silhouette)
  const topGrad = ctx.createLinearGradient(0, 0, 1024, 0);
  topGrad.addColorStop(0.0, '#b97335');
  topGrad.addColorStop(0.3, '#e7a968');
  topGrad.addColorStop(0.55, '#c47c3c');
  topGrad.addColorStop(0.85, '#f0bb7d');
  topGrad.addColorStop(1.0, '#b97335');
  ctx.fillStyle = topGrad;
  ctx.fillRect(0, 0, 1024, 156);

  // Dark matte body
  ctx.fillStyle = '#111827';
  ctx.fillRect(0, 156, 1024, 356);

  // Crisp metallic divider ring
  ctx.fillStyle = '#fde68a';
  ctx.fillRect(0, 152, 1024, 6);

  // Draw symbols at front facing side (u ≈ 0.5)
  const cx = 512;

  // Big crisp '+' on upper band
  ctx.fillStyle = '#fff5f7';
  ctx.font = '900 92px Inter, sans-serif';
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('+', cx, 84);

  // '1.5V' badge in center
  ctx.fillStyle = '#94a3b8';
  ctx.font = '800 54px Inter, sans-serif';
  ctx.fillText('1.5V', cx, 265);

  ctx.fillStyle = '#64748b';
  ctx.font = '700 28px Inter, sans-serif';
  ctx.fillText('BATTERY', cx, 322);

  // Big crisp '−' near bottom
  ctx.fillStyle = '#38bdf8';
  ctx.font = '900 100px Inter, sans-serif';
  ctx.fillText('−', cx, 430);

  const tex = new THREE.CanvasTexture(c);
  tex.colorSpace = THREE.SRGBColorSpace;
  return tex;
}

// ===========================================================================
// BEAT 1 GROUP: 3D COPPER ATOM (0.0s – 5.0s)
// ===========================================================================
const atomGroup = new THREE.Group();
scene.add(atomGroup);

// Nucleus cluster (protons + neutrons)
const nucleusGroup = new THREE.Group();
atomGroup.add(nucleusGroup);

const protonMat = new THREE.MeshStandardMaterial({
  color: 0xff4d6d,
  emissive: 0xe11d48,
  emissiveIntensity: 0.75,
  roughness: 0.28,
  metalness: 0.25,
});
const neutronMat = new THREE.MeshStandardMaterial({
  color: 0x94a3b8,
  emissive: 0x1e293b,
  emissiveIntensity: 0.2,
  roughness: 0.35,
  metalness: 0.55,
});

const nucleonGeo = new THREE.SphereGeometry(0.24, 24, 24);
const randAtom = seededRandom(42);
const nucleonCount = 22;
for (let i = 0; i < nucleonCount; i++) {
  const phi = Math.acos(1 - (2 * (i + 0.5)) / nucleonCount);
  const theta = Math.PI * (1 + Math.sqrt(5)) * i;
  const r = i < 4 ? 0.16 : 0.36 + randAtom() * 0.08;
  const m = new THREE.Mesh(nucleonGeo, i % 2 === 0 ? protonMat : neutronMat);
  m.position.set(
    r * Math.sin(phi) * Math.cos(theta),
    r * Math.sin(phi) * Math.sin(theta),
    r * Math.cos(phi)
  );
  nucleusGroup.add(m);
}

const nucleusGlow = new THREE.Sprite(
  new THREE.SpriteMaterial({
    map: coralGlowTex,
    transparent: true,
    blending: THREE.AdditiveBlending,
    depthWrite: false,
    opacity: 0.7,
  })
);
nucleusGlow.scale.setScalar(2.4);
nucleusGroup.add(nucleusGlow);

// 3 Tilted Orbital Shells + Orbiting Electrons with curved glowing trails
const orbitSpecs = [
  { radius: 1.25, tiltX: 0.95, tiltY: 0.35, tiltZ: 0.2, speed: 1.9, count: 2, phaseOffset: 0.4 },
  { radius: 1.68, tiltX: -0.85, tiltY: 0.55, tiltZ: 0.75, speed: 1.35, count: 3, phaseOffset: 1.1 },
  { radius: 2.02, tiltX: 0.38, tiltY: -0.5, tiltZ: -0.4, speed: 1.05, count: 2, phaseOffset: 2.2 },
];

const atomElectrons = [];
const orbitRingMat = new THREE.MeshBasicMaterial({
  color: 0x38bdf8,
  transparent: true,
  opacity: 0.24,
});

for (const spec of orbitSpecs) {
  const shell = new THREE.Group();
  shell.rotation.set(spec.tiltX, spec.tiltY, spec.tiltZ);
  atomGroup.add(shell);

  const ring = new THREE.Mesh(new THREE.TorusGeometry(spec.radius, 0.015, 12, 120), orbitRingMat);
  shell.add(ring);

  for (let k = 0; k < spec.count; k++) {
    const eMesh = createElectronMesh(1.15);
    shell.add(eMesh);

    // Build a short luminous arc trail behind the electron
    const trailPts = [];
    const trailLen = 14;
    for (let j = 0; j < trailLen; j++) {
      const a = -(j / (trailLen - 1)) * 0.55;
      trailPts.push(new THREE.Vector3(Math.cos(a) * spec.radius, Math.sin(a) * spec.radius, 0));
    }
    const trailGeo = new THREE.BufferGeometry().setFromPoints(trailPts);
    const trailMat = new THREE.LineBasicMaterial({
      color: 0x38bdf8,
      transparent: true,
      opacity: 0.55,
    });
    const trail = new THREE.Line(trailGeo, trailMat);
    shell.add(trail);

    atomElectrons.push({
      shell,
      eMesh,
      trail,
      radius: spec.radius,
      speed: spec.speed,
      baseAngle: spec.phaseOffset + (k / spec.count) * Math.PI * 2,
    });
  }
}

// ===========================================================================
// BEAT 2 GROUP: INSIDE A COPPER WIRE CROSS-SECTION (4.5s – 9.8s)
// ===========================================================================
const wireSectionGroup = new THREE.Group();
wireSectionGroup.visible = false;
scene.add(wireSectionGroup);

// Sleek cutaway copper cylinder (back half opaque metallic copper, front half open/faint glass)
// Note: CylinderGeometry rotated z=PI/2 keeps local +Z facing the camera (theta=0 is +Z, theta=PI is -Z).
const copperOuterMat = new THREE.MeshStandardMaterial({
  color: 0xd47942,
  metalness: 0.88,
  roughness: 0.24,
  side: THREE.DoubleSide,
});
const wireBackShell = new THREE.Mesh(
  new THREE.CylinderGeometry(1.62, 1.62, 7.6, 48, 1, true, Math.PI * 0.48, Math.PI * 1.04),
  copperOuterMat
);
wireBackShell.rotation.z = Math.PI / 2;
wireSectionGroup.add(wireBackShell);

// Inner dark cavity lining behind the atoms
const wireInnerMat = new THREE.MeshStandardMaterial({
  color: 0x26140b,
  metalness: 0.55,
  roughness: 0.52,
  side: THREE.BackSide,
});
const wireInnerShell = new THREE.Mesh(
  new THREE.CylinderGeometry(1.52, 1.52, 7.58, 48, 1, true, Math.PI * 0.48, Math.PI * 1.04),
  wireInnerMat
);
wireInnerShell.rotation.z = Math.PI / 2;
wireSectionGroup.add(wireInnerShell);

// Front glass cutaway cover so viewer clearly sees it's a round copper wire without blocking atoms
const wireFrontGlass = new THREE.Mesh(
  new THREE.CylinderGeometry(1.62, 1.62, 7.6, 48, 1, true, -Math.PI * 0.52, Math.PI * 1.04),
  new THREE.MeshPhysicalMaterial({
    color: 0xf59e0b,
    transparent: true,
    opacity: 0.10,
    roughness: 0.12,
    metalness: 0.08,
    clearcoat: 1.0,
    depthWrite: false,
  })
);
wireFrontGlass.rotation.z = Math.PI / 2;
wireSectionGroup.add(wireFrontGlass);

// End copper rings to frame the cutaway cleanly
const endRingGeo = new THREE.TorusGeometry(1.58, 0.08, 16, 64);
const endRingL = new THREE.Mesh(endRingGeo, copperOuterMat);
endRingL.rotation.y = Math.PI / 2;
endRingL.position.x = -3.8;
wireSectionGroup.add(endRingL);

const endRingR = new THREE.Mesh(endRingGeo, copperOuterMat);
endRingR.rotation.y = Math.PI / 2;
endRingR.position.x = 3.8;
wireSectionGroup.add(endRingR);

// 3D Lattice of Copper Atom Cores (+) inside the wire
const copperIonMat = new THREE.MeshStandardMaterial({
  color: 0xe87b4c,
  emissive: 0x9a3412,
  emissiveIntensity: 0.45,
  metalness: 0.65,
  roughness: 0.25,
});
const copperIonGeo = new THREE.SphereGeometry(0.28, 22, 22);
const copperIons = [];

const cols = 6;
const rows = 3;
for (let c = 0; c < cols; c++) {
  for (let r = 0; r < rows; r++) {
    for (let d = 0; d < 2; d++) {
      const x = lerp(-2.9, 2.9, c / (cols - 1));
      const y = (r - 1) * 0.82;
      const z = (d - 0.5) * 0.78;
      // Keep inside cylinder radius
      if (Math.hypot(y, z) > 1.25) continue;
      const ion = new THREE.Mesh(copperIonGeo, copperIonMat);
      ion.position.set(x, y, z);
      wireSectionGroup.add(ion);
      copperIons.push({ mesh: ion, base: new THREE.Vector3(x, y, z), phase: c * 1.3 + r * 2.1 + d * 0.7 });
    }
  }
}

// 28 Free Electrons drifting randomly from atom to atom inside the copper wire
const randWire = seededRandom(1337);
const freeElectrons = [];
for (let i = 0; i < 28; i++) {
  const e = createElectronMesh(1.0);
  wireSectionGroup.add(e);
  freeElectrons.push({
    mesh: e,
    bx: lerp(-3.1, 3.1, randWire()),
    by: lerp(-0.9, 0.9, randWire()),
    bz: lerp(-0.7, 0.7, randWire()),
    ax: 0.45 + randWire() * 0.55,
    ay: 0.28 + randWire() * 0.35,
    az: 0.22 + randWire() * 0.3,
    fx: 1.1 + randWire() * 1.4,
    fy: 1.3 + randWire() * 1.6,
    fz: 1.0 + randWire() * 1.2,
    px: randWire() * Math.PI * 2,
    py: randWire() * Math.PI * 2,
    pz: randWire() * Math.PI * 2,
  });
}

// ===========================================================================
// BEAT 3 & 4 GROUP: COMPLETE 3D CIRCUIT (BATTERY + WIRES + BULB) (9.5s – 20.0s)
// ===========================================================================
const circuitGroup = new THREE.Group();
circuitGroup.visible = false;
scene.add(circuitGroup);

// Studio floor grid subtly illuminated by the glowing bulb
const floorMat = new THREE.MeshStandardMaterial({
  color: 0x090f1d,
  roughness: 0.42,
  metalness: 0.35,
});
const floorMesh = new THREE.Mesh(new THREE.PlaneGeometry(24, 24), floorMat);
floorMesh.rotation.x = -Math.PI / 2;
floorMesh.position.y = -2.25;
circuitGroup.add(floorMesh);

const gridHelper = new THREE.GridHelper(20, 24, 0x1e3a5f, 0x111c33);
gridHelper.position.y = -2.24;
gridHelper.material.transparent = true;
gridHelper.material.opacity = 0.45;
circuitGroup.add(gridHelper);

// --- 3D BATTERY (Left side: x = -1.75) ---
const batteryGroup = new THREE.Group();
batteryGroup.position.set(-1.72, -0.35, 0);
circuitGroup.add(batteryGroup);

const battTex = createBatteryLabelTexture();
const battBody = new THREE.Mesh(
  new THREE.CylinderGeometry(0.62, 0.62, 2.35, 48),
  new THREE.MeshStandardMaterial({
    map: battTex,
    roughness: 0.32,
    metalness: 0.38,
  })
);
// Orient the '+ / 1.5V / -' text directly toward camera (+Z)
battBody.rotation.y = Math.PI;
batteryGroup.add(battBody);

const metalTerminalMat = new THREE.MeshStandardMaterial({
  color: 0xdbeafe,
  metalness: 0.92,
  roughness: 0.18,
});

// Top cap (+)
const battTopCap = new THREE.Mesh(new THREE.CylinderGeometry(0.60, 0.62, 0.08, 40), metalTerminalMat);
battTopCap.position.y = 1.20;
batteryGroup.add(battTopCap);

const battPlusNub = new THREE.Mesh(new THREE.CylinderGeometry(0.24, 0.26, 0.22, 32), metalTerminalMat);
battPlusNub.position.y = 1.33;
batteryGroup.add(battPlusNub);

// Bottom base (-)
const battBotCap = new THREE.Mesh(new THREE.CylinderGeometry(0.62, 0.60, 0.12, 40), metalTerminalMat);
battBotCap.position.y = -1.22;
batteryGroup.add(battBotCap);

// Glowing terminal rings (+ coral, - cyan) that pulse when activated
const plusRingMat = new THREE.MeshBasicMaterial({ color: 0xfb7185, transparent: true, opacity: 0.0 });
const plusRing = new THREE.Mesh(new THREE.TorusGeometry(0.38, 0.035, 16, 48), plusRingMat);
plusRing.rotation.x = Math.PI / 2;
plusRing.position.y = 1.34;
batteryGroup.add(plusRing);

const minusRingMat = new THREE.MeshBasicMaterial({ color: 0x38bdf8, transparent: true, opacity: 0.0 });
const minusRing = new THREE.Mesh(new THREE.TorusGeometry(0.54, 0.035, 16, 48), minusRingMat);
minusRing.rotation.x = Math.PI / 2;
minusRing.position.y = -1.26;
batteryGroup.add(minusRing);

// --- 3D LIGHT BULB + SOCKET (Right side: x = +1.48) ---
const bulbGroup = new THREE.Group();
bulbGroup.position.set(1.48, -0.55, 0);
circuitGroup.add(bulbGroup);

// Sleek dark ceramic socket base
const socketBase = new THREE.Mesh(
  new THREE.CylinderGeometry(0.68, 0.76, 0.56, 40),
  new THREE.MeshStandardMaterial({ color: 0x1e293b, roughness: 0.45, metalness: 0.35 })
);
socketBase.position.y = -1.12;
bulbGroup.add(socketBase);

// Threaded brass screw collar
const brassMat = new THREE.MeshStandardMaterial({
  color: 0xd9a05b,
  metalness: 0.9,
  roughness: 0.24,
});
const screwBase = new THREE.Mesh(new THREE.CylinderGeometry(0.42, 0.40, 0.62, 36), brassMat);
screwBase.position.y = -0.58;
bulbGroup.add(screwBase);

// Brass threads
for (let i = 0; i < 4; i++) {
  const thread = new THREE.Mesh(new THREE.TorusGeometry(0.42, 0.032, 12, 36), brassMat);
  thread.rotation.x = Math.PI / 2;
  thread.position.y = -0.78 + i * 0.13;
  bulbGroup.add(thread);
}

// Smoothly splined glass envelope (real classic A19 bulb lathe profile!)
const bulbSpline = new THREE.SplineCurve([
  new THREE.Vector2(0.41, -0.28),
  new THREE.Vector2(0.43, 0.0),
  new THREE.Vector2(0.57, 0.28),
  new THREE.Vector2(0.84, 0.66),
  new THREE.Vector2(0.96, 1.06),
  new THREE.Vector2(0.92, 1.44),
  new THREE.Vector2(0.72, 1.76),
  new THREE.Vector2(0.38, 1.96),
  new THREE.Vector2(0.01, 2.02),
]);
const bulbGlassGeo = new THREE.LatheGeometry(bulbSpline.getPoints(48), 56);
const bulbGlassMat = new THREE.MeshPhysicalMaterial({
  color: 0xeef6ff,
  transparent: true,
  opacity: 0.22,
  roughness: 0.08,
  metalness: 0.05,
  reflectivity: 0.95,
  clearcoat: 1.0,
  clearcoatRoughness: 0.06,
  side: THREE.FrontSide,
  depthWrite: false,
});
const bulbGlass = new THREE.Mesh(bulbGlassGeo, bulbGlassMat);
bulbGroup.add(bulbGlass);

// Internal glass stem
const stemMat = new THREE.MeshPhysicalMaterial({
  color: 0xcbd5e1,
  transparent: true,
  opacity: 0.35,
  roughness: 0.15,
});
const glassStem = new THREE.Mesh(new THREE.CylinderGeometry(0.11, 0.18, 0.72, 20), stemMat);
glassStem.position.y = 0.08;
bulbGroup.add(glassStem);

// Twin metal lead-in support wires inside bulb
const leadWireMat = new THREE.MeshStandardMaterial({ color: 0x94a3b8, metalness: 0.85, roughness: 0.25 });
const leftLeadCurve = new THREE.CatmullRomCurve3([
  new THREE.Vector3(-0.14, -0.25, 0),
  new THREE.Vector3(-0.22, 0.45, 0),
  new THREE.Vector3(-0.34, 0.92, 0),
]);
const rightLeadCurve = new THREE.CatmullRomCurve3([
  new THREE.Vector3(0.14, -0.25, 0),
  new THREE.Vector3(0.22, 0.45, 0),
  new THREE.Vector3(0.34, 0.92, 0),
]);
bulbGroup.add(new THREE.Mesh(new THREE.TubeGeometry(leftLeadCurve, 20, 0.022, 10, false), leadWireMat));
bulbGroup.add(new THREE.Mesh(new THREE.TubeGeometry(rightLeadCurve, 20, 0.022, 10, false), leadWireMat));

// Coiled 3D Helical Tungsten Filament!
const filamentPts = [];
const coilTurns = 11;
const coilSteps = 140;
for (let i = 0; i <= coilSteps; i++) {
  const u = i / coilSteps;
  const x = lerp(-0.34, 0.34, u);
  const archY = 0.92 + Math.sin(u * Math.PI) * 0.24;
  const angle = u * coilTurns * Math.PI * 2;
  const rCoil = 0.068 * Math.sin(u * Math.PI * 0.9 + 0.15);
  filamentPts.push(new THREE.Vector3(x, archY + Math.cos(angle) * rCoil, Math.sin(angle) * rCoil));
}
const filamentCurve = new THREE.CatmullRomCurve3(filamentPts);
const filamentMat = new THREE.MeshStandardMaterial({
  color: 0x64748b,
  emissive: 0xff6b00,
  emissiveIntensity: 0.0,
  metalness: 0.7,
  roughness: 0.3,
});
const filamentMesh = new THREE.Mesh(new THREE.TubeGeometry(filamentCurve, 120, 0.022, 8, false), filamentMat);
bulbGroup.add(filamentMesh);

// Dynamic Bulb Glow Sprites & Real 3D Point Light
const bulbInnerGlowMat = new THREE.SpriteMaterial({
  map: warmGlowTex,
  transparent: true,
  blending: THREE.AdditiveBlending,
  depthWrite: false,
  opacity: 0.0,
});
const bulbInnerGlow = new THREE.Sprite(bulbInnerGlowMat);
bulbInnerGlow.position.set(0, 1.08, 0);
bulbInnerGlow.scale.setScalar(2.4);
bulbGroup.add(bulbInnerGlow);

const bulbOuterGlowMat = new THREE.SpriteMaterial({
  map: warmGlowTex,
  transparent: true,
  blending: THREE.AdditiveBlending,
  depthWrite: false,
  opacity: 0.0,
});
const bulbOuterGlow = new THREE.Sprite(bulbOuterGlowMat);
bulbOuterGlow.position.set(0, 1.08, 0);
bulbOuterGlow.scale.setScalar(5.8);
bulbGroup.add(bulbOuterGlow);

const bulbLight = new THREE.PointLight(0xffcb6b, 0, 16, 1.6);
bulbLight.position.set(1.48, 0.55, 0.2);
circuitGroup.add(bulbLight);

// Subtle warm shimmer sparks around glowing bulb filament
const sparkParticles = [];
const randSparks = seededRandom(99);
for (let i = 0; i < 16; i++) {
  const spMat = new THREE.SpriteMaterial({
    map: warmGlowTex,
    transparent: true,
    blending: THREE.AdditiveBlending,
    depthWrite: false,
    opacity: 0,
  });
  const sp = new THREE.Sprite(spMat);
  sp.scale.setScalar(0.18 + randSparks() * 0.22);
  bulbGroup.add(sp);
  sparkParticles.push({
    sprite: sp,
    mat: spMat,
    angle: randSparks() * Math.PI * 2,
    radius: 0.25 + randSparks() * 0.55,
    speed: 0.5 + randSparks() * 0.7,
    yBase: 0.85 + randSparks() * 0.5,
    phase: randSparks() * Math.PI * 2,
  });
}

// --- COMPLETE 3D CIRCUIT WIRE LOOP (Exact path electrons travel!) ---
// Electron flow: Battery (-) bottom -> lower wire -> bulb left lead -> filament -> bulb right lead -> upper wire -> Battery (+) top
const circuitLoopPts = [
  // Battery (-) bottom terminal
  new THREE.Vector3(-1.72, -1.62, 0.0),
  new THREE.Vector3(-1.72, -2.02, 0.0),
  new THREE.Vector3(-1.35, -2.08, 0.0),
  // Lower wire across to bulb left socket
  new THREE.Vector3(-0.15, -2.08, 0.0),
  new THREE.Vector3(0.95, -2.08, 0.0),
  new THREE.Vector3(1.22, -1.85, 0.0),
  new THREE.Vector3(1.26, -1.35, 0.0),
  // Up left lead inside bulb
  new THREE.Vector3(1.26, -0.30, 0.0),
  new THREE.Vector3(1.14, 0.37, 0.0),
  // Through bulb filament arch
  new THREE.Vector3(1.48, 0.61, 0.0),
  new THREE.Vector3(1.82, 0.37, 0.0),
  // Down right lead inside bulb & out to upper return wire
  new THREE.Vector3(1.74, -0.35, 0.0),
  new THREE.Vector3(1.92, -1.30, 0.0),
  new THREE.Vector3(2.38, -1.30, 0.0),
  new THREE.Vector3(2.58, -0.80, 0.0),
  new THREE.Vector3(2.58, 1.55, 0.0),
  new THREE.Vector3(2.25, 1.98, 0.0),
  // Upper wire returning to Battery (+) top terminal
  new THREE.Vector3(0.45, 2.02, 0.0),
  new THREE.Vector3(-1.30, 2.02, 0.0),
  new THREE.Vector3(-1.72, 1.80, 0.0),
  new THREE.Vector3(-1.72, 1.02, 0.0),
];

// External wire segments (excluding inside battery & inside bulb glass) rendered as sleek translucent copper-tinted tubes
const lowerWireCurve = new THREE.CatmullRomCurve3([
  new THREE.Vector3(-1.72, -1.62, 0.0),
  new THREE.Vector3(-1.72, -2.02, 0.0),
  new THREE.Vector3(-1.30, -2.08, 0.0),
  new THREE.Vector3(-0.10, -2.08, 0.0),
  new THREE.Vector3(0.95, -2.08, 0.0),
  new THREE.Vector3(1.20, -1.86, 0.0),
  new THREE.Vector3(1.22, -1.52, 0.0),
]);

const upperWireCurve = new THREE.CatmullRomCurve3([
  new THREE.Vector3(1.78, -1.52, 0.0),
  new THREE.Vector3(2.35, -1.48, 0.0),
  new THREE.Vector3(2.58, -1.05, 0.0),
  new THREE.Vector3(2.58, 1.50, 0.0),
  new THREE.Vector3(2.25, 1.98, 0.0),
  new THREE.Vector3(0.45, 2.02, 0.0),
  new THREE.Vector3(-1.35, 2.02, 0.0),
  new THREE.Vector3(-1.72, 1.78, 0.0),
  new THREE.Vector3(-1.72, 1.02, 0.0),
]);

const translucentWireMat = new THREE.MeshPhysicalMaterial({
  color: 0xd97745,
  emissive: 0x3a1c0c,
  emissiveIntensity: 0.35,
  transparent: true,
  opacity: 0.34,
  roughness: 0.18,
  metalness: 0.45,
  depthWrite: false,
});

const innerWireCoreMat = new THREE.MeshBasicMaterial({
  color: 0x38bdf8,
  transparent: true,
  opacity: 0.14,
});

for (const c of [lowerWireCurve, upperWireCurve]) {
  circuitGroup.add(new THREE.Mesh(new THREE.TubeGeometry(c, 96, 0.14, 18, false), translucentWireMat));
  circuitGroup.add(new THREE.Mesh(new THREE.TubeGeometry(c, 96, 0.03, 10, false), innerWireCoreMat));
}

// Copper terminal clips where wires meet battery & socket
const clipMat = new THREE.MeshStandardMaterial({ color: 0xd97745, metalness: 0.88, roughness: 0.24 });
const clipPositions = [
  [-1.72, -1.62, 0],
  [-1.72, 1.02, 0],
  [1.22, -1.52, 0],
  [1.78, -1.52, 0],
];
for (const pos of clipPositions) {
  const clip = new THREE.Mesh(new THREE.CylinderGeometry(0.18, 0.18, 0.18, 20), clipMat);
  clip.position.set(...pos);
  circuitGroup.add(clip);
}

// Complete closed electron travel spline (including internal battery pass so density stays uniform)
const fullElectronCurve = new THREE.CatmullRomCurve3([
  ...circuitLoopPts,
  new THREE.Vector3(-1.72, -0.35, 0.0),
], true, 'catmullrom', 0.25);

const CIRCUIT_ELECTRON_COUNT = 34;
const circuitElectrons = [];
for (let i = 0; i < CIRCUIT_ELECTRON_COUNT; i++) {
  const e = createElectronMesh(0.92);
  circuitGroup.add(e);
  circuitElectrons.push({ mesh: e, u0: i / CIRCUIT_ELECTRON_COUNT, jitterSeed: i * 1.93 });
}

// Subtle directional chevrons along lower & upper wires showing electron flow direction
const chevronShape = new THREE.ConeGeometry(0.13, 0.28, 16);
const chevronMat = new THREE.MeshBasicMaterial({ color: 0x38bdf8, transparent: true, opacity: 0.0 });
const flowChevrons = [
  { pos: new THREE.Vector3(-0.35, -2.08, 0.22), rotZ: -Math.PI / 2 }, // pointing right on bottom wire
  { pos: new THREE.Vector3(0.45, -2.08, 0.22), rotZ: -Math.PI / 2 },
  { pos: new THREE.Vector3(2.58, 0.35, 0.22), rotZ: 0 },              // pointing up on right wire
  { pos: new THREE.Vector3(0.35, 2.02, 0.22), rotZ: Math.PI / 2 },    // pointing left on top wire
  { pos: new THREE.Vector3(-0.55, 2.02, 0.22), rotZ: Math.PI / 2 },
];
for (const ch of flowChevrons) {
  const m = new THREE.Mesh(chevronShape, chevronMat);
  m.position.copy(ch.pos);
  m.rotation.z = ch.rotZ;
  circuitGroup.add(m);
}

// ===========================================================================
// DOM & 3D-Projected Callout Overlay System
// ===========================================================================
const progressFill = document.getElementById('progress-fill');
const kickerEl = document.getElementById('kicker');
const headlineEl = document.getElementById('headline');
const headlineWrap = document.getElementById('headline-wrap');
const captionCard = document.getElementById('caption-card');
const captionTextEl = document.getElementById('caption-text');
const subPillEl = document.getElementById('sub-pill');
const footerNoteEl = document.getElementById('footer-note');
const calloutsRoot = document.getElementById('callouts');
const leaderSvg = document.getElementById('leader-svg');

// Pre-create reusable callout slots (up to 3 simultaneous)
const calloutEls = [];
for (let i = 0; i < 3; i++) {
  const el = document.createElement('div');
  el.className = 'callout cyan';
  el.innerHTML = `<span class="callout-dot"></span><span class="callout-label"></span>`;
  el.style.opacity = '0';
  calloutsRoot.appendChild(el);
  calloutEls.push(el);
}

function projectToScreen(worldVec3) {
  const v = worldVec3.clone().project(camera);
  return {
    x: (v.x * 0.5 + 0.5) * WIDTH,
    y: (-v.y * 0.5 + 0.5) * HEIGHT,
  };
}

// Storyboard Beats (cleanly paced for text-only reading)
const BEATS = [
  {
    start: 0.0,
    end: 4.8,
    kicker: 'STEP 01 · THE BUILDING BLOCKS',
    headline: `WHAT IS <span class="hl-cyan">ELECTRICITY</span>?`,
    caption: `Everything around you is made of tiny <strong>atoms</strong> — with lightweight <strong class="hl-cyan">electrons (−)</strong> orbiting their core.`,
    subPill: null,
  },
  {
    start: 4.8,
    end: 9.8,
    kicker: 'STEP 02 · INSIDE A WIRE',
    headline: `<span class="hl-cyan">FREE</span> ELECTRONS`,
    caption: `Inside metals like <strong>copper</strong>, outer electrons easily break loose and hop from atom to atom.`,
    subPill: { appearAt: 6.8, text: 'No battery yet → electrons drift randomly' },
  },
  {
    start: 9.8,
    end: 14.8,
    kicker: 'STEP 03 · VOLTAGE (THE PUSH)',
    headline: `ADD A <span class="hl-gold">BATTERY</span>`,
    caption: `A battery creates an electrical push called <strong class="hl-gold">Voltage</strong> — moving electrons in <strong>one direction</strong>.`,
    subPill: { appearAt: 11.6, text: '− pushes electrons away · + pulls them in' },
  },
  {
    start: 14.8,
    end: 20.0,
    kicker: 'STEP 04 · ELECTRIC CURRENT',
    headline: `POWERING A <span class="hl-gold">LIGHT BULB</span>`,
    caption: `As electrons squeeze through the thin <strong>bulb filament</strong>, friction heats it until it glows bright.`,
    subPill: { appearAt: 17.2, text: '⚡ Electricity is simply the flow of electrons' },
  },
];

function updateOverlays(t, activeCallouts) {
  progressFill.style.width = `${clamp((t / DURATION) * 100, 0, 100).toFixed(2)}%`;

  // Find active beat
  let beat = BEATS[BEATS.length - 1];
  for (const b of BEATS) {
    if (t >= b.start && t < b.end) {
      beat = b;
      break;
    }
  }

  // Smooth fade in/out near beat boundaries
  const fadeIn = smoothstep(beat.start, beat.start + 0.42, t);
  const fadeOut = beat.end < DURATION ? 1 - smoothstep(beat.end - 0.35, beat.end, t) : 1;
  const vis = fadeIn * fadeOut;

  kickerEl.textContent = beat.kicker;
  headlineEl.innerHTML = beat.headline;
  headlineWrap.style.opacity = vis.toFixed(3);
  headlineWrap.style.transform = `translateY(${((1 - easeOutCubic(fadeIn)) * 18).toFixed(1)}px)`;

  const capIn = smoothstep(beat.start + 0.25, beat.start + 0.7, t);
  const capVis = capIn * fadeOut;
  captionTextEl.innerHTML = beat.caption;
  captionCard.style.opacity = capVis.toFixed(3);
  captionCard.style.transform = `translateY(${((1 - easeOutCubic(capIn)) * 22).toFixed(1)}px)`;

  if (beat.subPill) {
    const spIn = smoothstep(beat.subPill.appearAt, beat.subPill.appearAt + 0.45, t);
    const spVis = spIn * fadeOut;
    subPillEl.textContent = beat.subPill.text;
    subPillEl.style.opacity = spVis.toFixed(3);
    subPillEl.style.transform = `translateY(${((1 - easeOutCubic(spIn)) * 14).toFixed(1)}px)`;
  } else {
    subPillEl.style.opacity = '0';
  }

  // Ending teaser for Part 2
  const footerVis = smoothstep(18.0, 18.7, t);
  footerNoteEl.textContent = 'Part 1 of 3 · Up next: Voltage vs. Current →';
  footerNoteEl.style.opacity = footerVis.toFixed(3);

  // Render 3D-tracked callouts & crisp SVG leader lines (clamped cleanly inside hero safe bounds!)
  let svgHtml = '';
  for (let i = 0; i < calloutEls.length; i++) {
    const el = calloutEls[i];
    const c = activeCallouts[i];
    if (!c || c.opacity <= 0.01) {
      el.style.opacity = '0';
      continue;
    }
    const anchor = projectToScreen(c.worldPos);
    const lx = clamp(anchor.x + c.offsetX, 220, WIDTH - 220);
    const ly = clamp(anchor.y + c.offsetY, 415, 1255);

    el.className = `callout ${c.theme}`;
    el.querySelector('.callout-label').textContent = c.label;
    el.style.left = `${lx.toFixed(1)}px`;
    el.style.top = `${ly.toFixed(1)}px`;
    el.style.opacity = c.opacity.toFixed(3);

    const strokeColor =
      c.theme === 'coral' ? '#fb7185' : c.theme === 'gold' ? '#fbbf24' : '#38bdf8';
    svgHtml += `
      <g opacity="${c.opacity.toFixed(3)}">
        <line x1="${anchor.x.toFixed(1)}" y1="${anchor.y.toFixed(1)}" x2="${lx.toFixed(1)}" y2="${ly.toFixed(1)}"
              stroke="${strokeColor}" stroke-width="2.5" stroke-dasharray="6 6" opacity="0.85" />
        <circle cx="${anchor.x.toFixed(1)}" cy="${anchor.y.toFixed(1)}" r="6.5" fill="${strokeColor}" />
        <circle cx="${anchor.x.toFixed(1)}" cy="${anchor.y.toFixed(1)}" r="13" fill="none" stroke="${strokeColor}" stroke-width="2" opacity="0.45" />
      </g>
    `;
  }
  leaderSvg.innerHTML = svgHtml;
}

// ===========================================================================
// Deterministic Master Timeline: window.renderAtTime(t)
// ===========================================================================
function updateScene(t) {
  const activeCallouts = [];

  // -------------------------------------------------------------------------
  // BEAT 1: 3D COPPER ATOM (0.0s – 5.0s)
  // -------------------------------------------------------------------------
  const atomVis = 1 - smoothstep(4.35, 4.95, t);
  atomGroup.visible = atomVis > 0.005;

  if (atomGroup.visible) {
    const atomScale = lerp(0.86, 1.0, easeOutCubic(clamp(t / 1.1, 0, 1))) * lerp(1.0, 0.25, smoothstep(4.35, 4.95, t));
    atomGroup.scale.setScalar(atomScale);
    atomGroup.position.set(0, 0.42, 0);
    atomGroup.rotation.y = t * 0.28;
    atomGroup.rotation.x = Math.sin(t * 0.5) * 0.08;

    nucleusGroup.rotation.y = -t * 0.55;
    nucleusGroup.rotation.x = t * 0.35;

    let trackedElectronWorld = new THREE.Vector3();
    for (let i = 0; i < atomElectrons.length; i++) {
      const ae = atomElectrons[i];
      const ang = ae.baseAngle + t * ae.speed;
      ae.eMesh.position.set(Math.cos(ang) * ae.radius, Math.sin(ang) * ae.radius, 0);
      ae.trail.rotation.z = ang;
      if (i === 2) {
        ae.eMesh.updateWorldMatrix(true, false);
        ae.eMesh.getWorldPosition(trackedElectronWorld);
      }
    }

    if (t < 4.7) {
      const nucOp = smoothstep(1.1, 1.65, t) * (1 - smoothstep(4.2, 4.65, t));
      activeCallouts.push({
        worldPos: new THREE.Vector3(0, 0.42, 0.42),
        offsetX: -245,
        offsetY: -225,
        label: 'Nucleus (+)',
        theme: 'coral',
        opacity: nucOp,
      });

      const elecOp = smoothstep(1.9, 2.45, t) * (1 - smoothstep(4.2, 4.65, t));
      activeCallouts.push({
        worldPos: trackedElectronWorld,
        offsetX: 165,
        offsetY: 160,
        label: 'Electrons (−)',
        theme: 'cyan',
        opacity: elecOp,
      });
    }
  }

  // -------------------------------------------------------------------------
  // BEAT 2: INSIDE A COPPER WIRE (4.5s – 10.0s)
  // -------------------------------------------------------------------------
  const wireIn = smoothstep(4.55, 5.25, t);
  const wireOut = 1 - smoothstep(9.35, 9.95, t);
  const wireVis = wireIn * wireOut;
  wireSectionGroup.visible = wireVis > 0.005;

  if (wireSectionGroup.visible) {
    const s = lerp(0.52, 0.74, easeOutCubic(wireIn)) * lerp(1.0, 0.42, smoothstep(9.35, 9.95, t));
    wireSectionGroup.scale.setScalar(s);
    wireSectionGroup.position.set(0, 0.48, 0);
    wireSectionGroup.rotation.y = lerp(-0.24, 0.18, smoothstep(4.8, 9.6, t));
    wireSectionGroup.rotation.x = 0.14 + Math.sin(t * 0.7) * 0.03;
    wireSectionGroup.rotation.z = -0.08;

    // Gentle thermal vibration of copper atom lattice
    for (const ion of copperIons) {
      ion.mesh.position.set(
        ion.base.x + Math.sin(t * 5.0 + ion.phase) * 0.025,
        ion.base.y + Math.cos(t * 5.6 + ion.phase) * 0.025,
        ion.base.z + Math.sin(t * 4.7 + ion.phase * 1.3) * 0.025
      );
    }

    // Free electrons bouncing randomly in all directions (no net drift)
    let heroFreeElecPos = new THREE.Vector3();
    for (let i = 0; i < freeElectrons.length; i++) {
      const fe = freeElectrons[i];
      const x = clamp(fe.bx + Math.sin(t * fe.fx + fe.px) * fe.ax, -3.3, 3.3);
      const y = clamp(fe.by + Math.cos(t * fe.fy + fe.py) * fe.ay, -1.15, 1.15);
      const z = clamp(fe.bz + Math.sin(t * fe.fz + fe.pz) * fe.az, -0.7, 1.1);
      fe.mesh.position.set(x, y, z);
      if (i === 10) {
        fe.mesh.updateWorldMatrix(true, false);
        fe.mesh.getWorldPosition(heroFreeElecPos);
      }
    }

    const lblOp = smoothstep(5.5, 6.1, t) * (1 - smoothstep(9.1, 9.5, t));
    const sampleIonWorld = new THREE.Vector3();
    copperIons[2].mesh.updateWorldMatrix(true, false);
    copperIons[2].mesh.getWorldPosition(sampleIonWorld);

    activeCallouts.push({
      worldPos: sampleIonWorld,
      offsetX: -75,
      offsetY: -245,
      label: 'Copper Atoms',
      theme: 'coral',
      opacity: lblOp,
    });
    activeCallouts.push({
      worldPos: heroFreeElecPos,
      offsetX: 60,
      offsetY: 245,
      label: 'Free Electrons (−)',
      theme: 'cyan',
      opacity: lblOp,
    });
  }

  // -------------------------------------------------------------------------
  // BEATS 3 & 4: COMPLETE 3D CIRCUIT — BATTERY + BULB (9.5s – 20.0s)
  // -------------------------------------------------------------------------
  const circuitIn = smoothstep(9.55, 10.35, t);
  circuitGroup.visible = circuitIn > 0.005;

  if (circuitGroup.visible) {
    const cs = lerp(0.75, 0.96, easeOutCubic(circuitIn));
    circuitGroup.scale.setScalar(cs);
    circuitGroup.position.set(-0.34, 0.72, 0);

    // Subtle rotation to keep 3D depth dynamic
    const orbitYaw = lerp(-0.18, 0.14, easeInOutCubic(clamp((t - 9.8) / 10.2, 0, 1)));
    circuitGroup.rotation.y = orbitYaw;
    circuitGroup.rotation.x = 0.11;

    // Battery switches ON smoothly at t = 10.9s
    const powerOn = smoothstep(10.85, 11.75, t);
    const pulseWave = Math.sin(t * 6.0) * 0.5 + 0.5;
    plusRingMat.opacity = powerOn * (0.45 + 0.45 * pulseWave);
    minusRingMat.opacity = powerOn * (0.45 + 0.45 * pulseWave);
    plusRing.scale.setScalar(1.0 + 0.16 * pulseWave * powerOn);
    minusRing.scale.setScalar(1.0 + 0.16 * pulseWave * powerOn);

    // Directional flow chevrons fade in once battery pushes
    chevronMat.opacity = smoothstep(11.3, 12.1, t) * (1 - smoothstep(15.2, 16.0, t)) * 0.72;
    innerWireCoreMat.opacity = lerp(0.08, 0.35, powerOn);

    // Exact integral of velocity v(t) so electron motion is silky-smooth with zero jumps!
    const flowTime = Math.max(0, t - 10.9);
    const flowSpeed = 0.145;
    const rampDur = 1.1;
    const distance =
      flowTime < rampDur
        ? (0.5 * flowSpeed * flowTime * flowTime) / rampDur
        : 0.5 * flowSpeed * rampDur + flowSpeed * (flowTime - rampDur);

    for (const ce of circuitElectrons) {
      const u = (ce.u0 + distance) % 1.0;
      const p = fullElectronCurve.getPointAt(u);

      // Hide electrons while passing inside the opaque battery core
      const insideBattery = p.x < -1.45 && p.y > -1.42 && p.y < 0.92;
      ce.mesh.visible = !insideBattery;

      const jitterAmt = (1 - powerOn) * 0.045;
      ce.mesh.position.set(
        p.x + Math.sin(t * 7.5 + ce.jitterSeed) * jitterAmt,
        p.y + Math.cos(t * 8.1 + ce.jitterSeed) * jitterAmt,
        p.z + Math.sin(t * 6.8 + ce.jitterSeed) * jitterAmt
      );

      ce.mesh.userData.spriteMat.opacity = lerp(0.75, 1.0, powerOn);
    }

    // Light Bulb Filament Heating & Glow (ramps up dramatically from 13.8s -> 16.6s!)
    const heat = easeInOutCubic(clamp((t - 13.8) / 2.6, 0, 1));
    const flicker = 1.0 + Math.sin(t * 11.0) * 0.025 * heat;

    const coldCol = new THREE.Color(0x64748b);
    const hotCol = new THREE.Color(0xfff5d6);
    filamentMat.color.copy(coldCol).lerp(hotCol, heat);

    const emberCol = new THREE.Color(0xff5a00);
    const incandCol = new THREE.Color(0xffcf66);
    filamentMat.emissive.copy(emberCol).lerp(incandCol, smoothstep(0.25, 1.0, heat));
    filamentMat.emissiveIntensity = heat * 5.2 * flicker;

    // Keep inner glow warm & crisp so the glowing tungsten coil stays readable inside the halo
    bulbInnerGlowMat.opacity = heat * 0.72 * flicker;
    bulbInnerGlow.scale.setScalar(lerp(1.0, 2.35, heat) * flicker);
    bulbOuterGlowMat.opacity = heat * 0.52 * flicker;
    bulbOuterGlow.scale.setScalar(lerp(2.2, 5.6, heat) * flicker);
    bulbLight.intensity = heat * 20.0 * flicker;
    bulbGlassMat.opacity = lerp(0.20, 0.27, heat);

    for (const sp of sparkParticles) {
      const a = sp.angle + t * sp.speed;
      const r = sp.radius * (0.8 + 0.35 * Math.sin(t * 2.2 + sp.phase));
      sp.sprite.position.set(
        Math.cos(a) * r,
        sp.yBase + Math.sin(t * 1.9 + sp.phase) * 0.22,
        Math.sin(a) * r * 0.6
      );
      sp.mat.opacity = heat * (0.24 + 0.28 * Math.sin(t * 4.5 + sp.phase));
    }

    circuitGroup.updateWorldMatrix(true, true);

    if (t >= 10.6 && t < 15.0) {
      const op3 = smoothstep(10.8, 11.4, t) * (1 - smoothstep(14.3, 14.8, t));
      const plusWorld = new THREE.Vector3(0, 1.35, 0).applyMatrix4(batteryGroup.matrixWorld);
      const minusWorld = new THREE.Vector3(0, -1.25, 0).applyMatrix4(batteryGroup.matrixWorld);

      activeCallouts.push({
        worldPos: plusWorld,
        offsetX: 165,
        offsetY: -120,
        label: '+ Attracts',
        theme: 'coral',
        opacity: op3,
      });
      activeCallouts.push({
        worldPos: minusWorld,
        offsetX: 190,
        offsetY: 110,
        label: '− Pushes Electrons',
        theme: 'cyan',
        opacity: op3,
      });
    }

    if (t >= 15.0) {
      const op4 = smoothstep(15.2, 15.9, t);
      const filWorld = new THREE.Vector3(0, 1.05, 0.1).applyMatrix4(bulbGroup.matrixWorld);
      const lowWireWorld = new THREE.Vector3(-0.35, -2.08, 0).applyMatrix4(circuitGroup.matrixWorld);

      activeCallouts.push({
        worldPos: filWorld,
        offsetX: -185,
        offsetY: -225,
        label: 'Hot Filament Glows',
        theme: 'gold',
        opacity: op4,
      });
      activeCallouts.push({
        worldPos: lowWireWorld,
        offsetX: 15,
        offsetY: -115,
        label: 'Electric Current',
        theme: 'cyan',
        opacity: op4,
      });
    }
  }

  // -------------------------------------------------------------------------
  // Smooth 3D Camera Choreography Across All 20 Seconds (9:16 Safe Framing!)
  // -------------------------------------------------------------------------
  const camPos = new THREE.Vector3();
  const camLook = new THREE.Vector3();

  if (t < 4.8) {
    // Beat 1: Clean full-atom framing well between headline and caption
    const u = easeInOutCubic(t / 4.8);
    camPos.set(lerp(-0.35, 0.3, u), lerp(0.55, 0.38, u), lerp(11.4, 9.8, u));
    camLook.set(0, 0.12, 0);
  } else if (t < 9.8) {
    // Beat 2: Full cutaway copper wire with end rings + lattice clearly visible
    const u = easeInOutCubic((t - 4.8) / 5.0);
    camPos.set(lerp(-0.45, 0.45, u), lerp(0.55, 0.42, u), lerp(11.2, 10.0, u));
    camLook.set(0, 0.15, 0);
  } else if (t < 14.8) {
    // Beat 3: Full 3D Circuit framed cleanly with generous left/right/bottom margins
    const u = easeInOutCubic((t - 9.8) / 5.0);
    camPos.set(lerp(-0.2, 0.15, u), lerp(1.15, 0.95, u), lerp(14.8, 13.8, u));
    camLook.set(0.0, 0.22, 0);
  } else {
    // Beat 4: Smooth push-in toward glowing Light Bulb while keeping flowing circuit framed
    const u = easeInOutCubic((t - 14.8) / 5.2);
    camPos.set(lerp(0.15, 0.85, u), lerp(0.95, 0.82, u), lerp(13.8, 11.4, u));
    camLook.set(lerp(0.0, 0.48, u), lerp(0.22, 0.35, u), 0);
  }

  camera.position.copy(camPos);
  camera.lookAt(camLook);
  camera.updateMatrixWorld();

  // Update DOM Typography & Projected Callouts
  updateOverlays(t, activeCallouts);
}

// Deterministic entry point called by scripts/render.mjs
window.renderAtTime = (t) => {
  updateScene(t);
  renderer.render(scene, camera);
};

// Initial frame for instant preview
window.renderAtTime(0);
