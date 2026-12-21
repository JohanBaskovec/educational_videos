import * as THREE from '/node_modules/three/build/three.module.js';
import {
  clamp,
  lerp,
  smoothstep,
  easeOutCubic,
  easeInOutCubic,
  seededRandom,
  createStudioEnvMap,
  GLOW_TEX,
  MATERIALS,
  createElectronMesh,
  createBattery,
  createLightBulb,
  createStudioFloor,
  addWireSegment,
} from './helpers.mjs';
import {
  buildVoltageCompareScene,
  buildResistanceScene,
  buildConductorInsulatorScene,
  buildSwitchScene,
  buildSeriesScene,
  buildParallelScene,
  buildShortCircuitScene,
  buildDcAcScene,
  buildGeneratorScene,
  buildPowerGridScene,
} from './scenes_extra.mjs';

const WIDTH = 1080;
const HEIGHT = 1920;
const DURATION = 120.0; // 2 minutes (16 beats × 7.5s = 1/3 slower than original 5.0s beats)

// ---------------------------------------------------------------------------
// Renderer, Scene, Camera & Studio Lighting
// ---------------------------------------------------------------------------
const canvas = document.getElementById('gl-canvas');
const renderer = new THREE.WebGLRenderer({
  canvas,
  antialias: false,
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
scene.environment = createStudioEnvMap(renderer);

scene.add(new THREE.HemisphereLight(0x8ec5fc, 0x0b1120, 0.92));

const keyLight = new THREE.DirectionalLight(0xfff5e4, 2.2);
keyLight.position.set(5, 8, 7);
scene.add(keyLight);

const rimLight = new THREE.DirectionalLight(0x38bdf8, 1.8);
rimLight.position.set(-7, 3, -4);
scene.add(rimLight);

const fillLight = new THREE.DirectionalLight(0x93c5fd, 0.72);
fillLight.position.set(0, -4, 6);
scene.add(fillLight);

// ===========================================================================
// SCENE 1 (Beat 1, 0.0–7.5s): 3D COPPER ATOM
// ===========================================================================
const atomGroup = new THREE.Group();
scene.add(atomGroup);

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

const nucleonGeo = new THREE.SphereGeometry(0.24, 22, 22);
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
    map: GLOW_TEX.coral,
    transparent: true,
    blending: THREE.AdditiveBlending,
    depthWrite: false,
    opacity: 0.7,
  })
);
nucleusGlow.scale.setScalar(2.4);
nucleusGroup.add(nucleusGlow);

const orbitSpecs = [
  { radius: 1.25, tiltX: 0.95, tiltY: 0.35, tiltZ: 0.2, speed: 1.25, count: 2, phaseOffset: 0.4 },
  { radius: 1.68, tiltX: -0.85, tiltY: 0.55, tiltZ: 0.75, speed: 0.92, count: 3, phaseOffset: 1.1 },
  { radius: 2.02, tiltX: 0.38, tiltY: -0.5, tiltZ: -0.4, speed: 0.70, count: 2, phaseOffset: 2.2 },
];

const atomElectrons = [];
const orbitRingMat = new THREE.MeshBasicMaterial({ color: 0x38bdf8, transparent: true, opacity: 0.25 });

for (const spec of orbitSpecs) {
  const shell = new THREE.Group();
  shell.rotation.set(spec.tiltX, spec.tiltY, spec.tiltZ);
  atomGroup.add(shell);

  shell.add(new THREE.Mesh(new THREE.TorusGeometry(spec.radius, 0.015, 10, 100), orbitRingMat));

  for (let k = 0; k < spec.count; k++) {
    const eMesh = createElectronMesh(1.1);
    shell.add(eMesh);

    const trailPts = [];
    for (let j = 0; j < 14; j++) {
      const a = -(j / 13) * 0.52;
      trailPts.push(new THREE.Vector3(Math.cos(a) * spec.radius, Math.sin(a) * spec.radius, 0));
    }
    const trail = new THREE.Line(
      new THREE.BufferGeometry().setFromPoints(trailPts),
      new THREE.LineBasicMaterial({ color: 0x38bdf8, transparent: true, opacity: 0.52 })
    );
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
// SCENE 2 (Beat 2, 7.5–15.0s): CUTAWAY COPPER WIRE & FREE ELECTRONS
// ===========================================================================
const wireSectionGroup = new THREE.Group();
wireSectionGroup.visible = false;
scene.add(wireSectionGroup);

const wireBackShell = new THREE.Mesh(
  new THREE.CylinderGeometry(1.62, 1.62, 7.6, 44, 1, true, Math.PI * 0.48, Math.PI * 1.04),
  MATERIALS.copperOuter
);
wireBackShell.rotation.z = Math.PI / 2;
wireSectionGroup.add(wireBackShell);

const wireInnerShell = new THREE.Mesh(
  new THREE.CylinderGeometry(1.52, 1.52, 7.58, 44, 1, true, Math.PI * 0.48, Math.PI * 1.04),
  new THREE.MeshStandardMaterial({ color: 0x26140b, metalness: 0.55, roughness: 0.52, side: THREE.BackSide })
);
wireInnerShell.rotation.z = Math.PI / 2;
wireSectionGroup.add(wireInnerShell);

const wireFrontGlass = new THREE.Mesh(
  new THREE.CylinderGeometry(1.62, 1.62, 7.6, 44, 1, true, -Math.PI * 0.52, Math.PI * 1.04),
  new THREE.MeshStandardMaterial({ color: 0xf59e0b, transparent: true, opacity: 0.10, roughness: 0.12, metalness: 0.1, depthWrite: false })
);
wireFrontGlass.rotation.z = Math.PI / 2;
wireSectionGroup.add(wireFrontGlass);

const endRingGeo = new THREE.TorusGeometry(1.58, 0.08, 14, 56);
for (const dx of [-3.8, 3.8]) {
  const ring = new THREE.Mesh(endRingGeo, MATERIALS.copperOuter);
  ring.rotation.y = Math.PI / 2;
  ring.position.x = dx;
  wireSectionGroup.add(ring);
}

const copperIonMat = new THREE.MeshStandardMaterial({
  color: 0xe87b4c,
  emissive: 0x9a3412,
  emissiveIntensity: 0.45,
  metalness: 0.65,
  roughness: 0.25,
});
const copperIonGeo = new THREE.SphereGeometry(0.28, 20, 20);
const copperIons = [];
for (let c = 0; c < 6; c++) {
  for (let r = 0; r < 3; r++) {
    for (let d = 0; d < 2; d++) {
      const x = lerp(-2.9, 2.9, c / 5);
      const y = (r - 1) * 0.82;
      const z = (d - 0.5) * 0.78;
      if (Math.hypot(y, z) > 1.25) continue;
      const ion = new THREE.Mesh(copperIonGeo, copperIonMat);
      ion.position.set(x, y, z);
      wireSectionGroup.add(ion);
      copperIons.push({ mesh: ion, base: new THREE.Vector3(x, y, z), phase: c * 1.3 + r * 2.1 + d * 0.7 });
    }
  }
}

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
    // 1/3 slower drift frequencies!
    fx: 0.75 + randWire() * 0.95,
    fy: 0.85 + randWire() * 1.05,
    fz: 0.68 + randWire() * 0.82,
    px: randWire() * Math.PI * 2,
    py: randWire() * Math.PI * 2,
    pz: randWire() * Math.PI * 2,
  });
}

// ===========================================================================
// SCENE 3 & 4 (Beats 3 & 4, 15.0–30.0s, plus Recap Backdrop 112.5–120.0s)
// ===========================================================================
const circuitGroup = new THREE.Group();
circuitGroup.visible = false;
scene.add(circuitGroup);
circuitGroup.add(createStudioFloor(-2.25));

const heroBatt = createBattery({ voltageText: '1.5V', subLabel: 'BATTERY', scale: 1.0 });
heroBatt.group.position.set(-1.72, -0.35, 0);
circuitGroup.add(heroBatt.group);

const heroBulb = createLightBulb({ scale: 1.0, withPointLight: true });
heroBulb.group.position.set(1.48, -0.55, 0);
circuitGroup.add(heroBulb.group);

const heroLowerWire = addWireSegment(circuitGroup, [
  new THREE.Vector3(-1.72, -1.62, 0.0),
  new THREE.Vector3(-1.72, -2.02, 0.0),
  new THREE.Vector3(-1.30, -2.08, 0.0),
  new THREE.Vector3(-0.10, -2.08, 0.0),
  new THREE.Vector3(0.95, -2.08, 0.0),
  new THREE.Vector3(1.20, -1.86, 0.0),
  new THREE.Vector3(1.22, -1.52, 0.0),
], 0.14, 72);

const heroUpperWire = addWireSegment(circuitGroup, [
  new THREE.Vector3(1.78, -1.52, 0.0),
  new THREE.Vector3(2.35, -1.48, 0.0),
  new THREE.Vector3(2.58, -1.05, 0.0),
  new THREE.Vector3(2.58, 1.50, 0.0),
  new THREE.Vector3(2.25, 1.98, 0.0),
  new THREE.Vector3(0.45, 2.02, 0.0),
  new THREE.Vector3(-1.35, 2.02, 0.0),
  new THREE.Vector3(-1.72, 1.78, 0.0),
  new THREE.Vector3(-1.72, 1.02, 0.0),
], 0.14, 80);

for (const pos of [[-1.72, -1.62, 0], [-1.72, 1.02, 0], [1.22, -1.52, 0], [1.78, -1.52, 0]]) {
  const clip = new THREE.Mesh(new THREE.CylinderGeometry(0.18, 0.18, 0.18, 18), MATERIALS.copperClip);
  clip.position.set(...pos);
  circuitGroup.add(clip);
}

const fullElectronCurve = new THREE.CatmullRomCurve3([
  new THREE.Vector3(-1.72, -1.62, 0.0),
  new THREE.Vector3(-1.72, -2.02, 0.0),
  new THREE.Vector3(-1.35, -2.08, 0.0),
  new THREE.Vector3(-0.15, -2.08, 0.0),
  new THREE.Vector3(0.95, -2.08, 0.0),
  new THREE.Vector3(1.22, -1.85, 0.0),
  new THREE.Vector3(1.26, -1.35, 0.0),
  new THREE.Vector3(1.26, -0.30, 0.0),
  new THREE.Vector3(1.14, 0.37, 0.0),
  new THREE.Vector3(1.48, 0.61, 0.0),
  new THREE.Vector3(1.82, 0.37, 0.0),
  new THREE.Vector3(1.74, -0.35, 0.0),
  new THREE.Vector3(1.92, -1.30, 0.0),
  new THREE.Vector3(2.38, -1.30, 0.0),
  new THREE.Vector3(2.58, -0.80, 0.0),
  new THREE.Vector3(2.58, 1.55, 0.0),
  new THREE.Vector3(2.25, 1.98, 0.0),
  new THREE.Vector3(0.45, 2.02, 0.0),
  new THREE.Vector3(-1.30, 2.02, 0.0),
  new THREE.Vector3(-1.72, 1.80, 0.0),
  new THREE.Vector3(-1.72, 1.02, 0.0),
  new THREE.Vector3(-1.72, -0.35, 0.0),
], true, 'catmullrom', 0.25);

const circuitElectrons = Array.from({ length: 34 }, (_, i) => {
  const e = createElectronMesh(0.92);
  circuitGroup.add(e);
  return { mesh: e, u0: i / 34, jitterSeed: i * 1.93 };
});

const chevronMat = new THREE.MeshBasicMaterial({ color: 0x38bdf8, transparent: true, opacity: 0.0 });
const chevronGeo = new THREE.ConeGeometry(0.13, 0.28, 14);
for (const ch of [
  { pos: [-0.35, -2.08, 0.22], rotZ: -Math.PI / 2 },
  { pos: [0.45, -2.08, 0.22], rotZ: -Math.PI / 2 },
  { pos: [2.58, 0.35, 0.22], rotZ: 0 },
  { pos: [0.35, 2.02, 0.22], rotZ: Math.PI / 2 },
  { pos: [-0.55, 2.02, 0.22], rotZ: Math.PI / 2 },
]) {
  const m = new THREE.Mesh(chevronGeo, chevronMat);
  m.position.set(...ch.pos);
  m.rotation.z = ch.rotZ;
  circuitGroup.add(m);
}

// ===========================================================================
// CHAPTERS 2–5 SPECIALIZED 3D SCENES
// ===========================================================================
const voltageCompareScene = buildVoltageCompareScene();
const resistanceScene = buildResistanceScene();
const conductorInsulatorScene = buildConductorInsulatorScene();
const switchScene = buildSwitchScene();
const seriesScene = buildSeriesScene();
const parallelScene = buildParallelScene();
const shortCircuitScene = buildShortCircuitScene();
const dcAcScene = buildDcAcScene();
const generatorScene = buildGeneratorScene();
const powerGridScene = buildPowerGridScene();

for (const s of [
  voltageCompareScene,
  resistanceScene,
  conductorInsulatorScene,
  switchScene,
  seriesScene,
  parallelScene,
  shortCircuitScene,
  dcAcScene,
  generatorScene,
  powerGridScene,
]) {
  scene.add(s.group);
}

// ===========================================================================
// 16-BEAT STORYBOARD (7.5s per beat = 120.0s total, relaxed text-only pacing!)
// ===========================================================================
const BEATS = [
  // CHAPTER 1: ATOMS & ELECTRONS (0.0 – 15.0s)
  {
    start: 0.0, end: 7.5,
    chapter: 'CH 1 · ATOMS',
    kicker: 'STEP 01 · THE BUILDING BLOCKS',
    headline: `WHAT IS <span class="hl-cyan">ELECTRICITY</span>?`,
    caption: `Everything around you is made of tiny <strong>atoms</strong> — with lightweight <strong class="hl-cyan">electrons (−)</strong> orbiting their core.`,
    subPill: null,
  },
  {
    start: 7.5, end: 15.0,
    chapter: 'CH 1 · ATOMS',
    kicker: 'STEP 02 · INSIDE A WIRE',
    headline: `<span class="hl-cyan">FREE</span> ELECTRONS`,
    caption: `Inside metals like <strong>copper</strong>, outer electrons easily break loose and hop from atom to atom.`,
    subPill: { offset: 2.8, text: 'No battery yet → electrons drift randomly' },
  },

  // CHAPTER 2: VOLTAGE & CURRENT (15.0 – 37.5s)
  {
    start: 15.0, end: 22.5,
    chapter: 'CH 2 · VOLTAGE & CURRENT',
    kicker: 'STEP 03 · VOLTAGE (THE PUSH)',
    headline: `ADD A <span class="hl-gold">BATTERY</span>`,
    caption: `A battery creates an electrical push called <strong class="hl-gold">Voltage</strong> — moving electrons in <strong>one direction</strong>.`,
    subPill: { offset: 2.8, text: '− pushes electrons away · + pulls them in' },
  },
  {
    start: 22.5, end: 30.0,
    chapter: 'CH 2 · VOLTAGE & CURRENT',
    kicker: 'STEP 04 · ELECTRIC CURRENT',
    headline: `POWERING A <span class="hl-gold">LIGHT BULB</span>`,
    caption: `As electrons squeeze through the thin <strong>bulb filament</strong>, friction heats it until it glows bright.`,
    subPill: { offset: 3.0, text: '⚡ Electricity is simply the flow of electrons' },
  },
  {
    start: 30.0, end: 37.5,
    chapter: 'CH 2 · VOLTAGE & CURRENT',
    kicker: 'STEP 05 · PUSH VS. FLOW',
    headline: `<span class="hl-gold">VOLTAGE</span> VS. <span class="hl-cyan">CURRENT</span>`,
    caption: `Higher <strong class="hl-gold">Voltage</strong> pushes harder — creating more <strong class="hl-cyan">Current</strong> (faster electron flow) and brighter light.`,
    subPill: { offset: 2.8, text: 'Voltage (V) = Push  ·  Current (A) = Flow Rate' },
  },

  // CHAPTER 3: RESISTANCE, CONDUCTORS & SWITCHES (37.5 – 60.0s)
  {
    start: 37.5, end: 45.0,
    chapter: 'CH 3 · RESISTANCE',
    kicker: 'STEP 06 · SLOWING THE FLOW',
    headline: `WHAT IS <span class="hl-coral">RESISTANCE</span>?`,
    caption: `<strong class="hl-coral">Resistance</strong> is anything that slows electrons down — like squeezing water through a narrow pipe.`,
    subPill: { offset: 2.8, text: 'Measured in Ohms (Ω) · Turns extra energy into heat' },
  },
  {
    start: 45.0, end: 52.5,
    chapter: 'CH 3 · RESISTANCE',
    kicker: 'STEP 07 · MATERIALS MATTER',
    headline: `<span class="hl-cyan">CONDUCTORS</span> VS. <span class="hl-coral">INSULATORS</span>`,
    caption: `<strong>Conductors</strong> like copper let electrons roam free. <strong>Insulators</strong> like rubber lock them tightly in place.`,
    subPill: { offset: 2.8, text: 'That is why metal wires are wrapped in plastic!' },
  },
  {
    start: 52.5, end: 60.0,
    chapter: 'CH 3 · RESISTANCE',
    kicker: 'STEP 08 · COMPLETE LOOPS',
    headline: `HOW A <span class="hl-green">SWITCH</span> WORKS`,
    caption: `Electrons need an unbroken loop. Flip a switch open, and the <strong>air gap</strong> stops the entire flow instantly.`,
    subPill: { offset: 2.8, text: 'Air is an insulator — electrons cannot jump the gap' },
  },

  // CHAPTER 4: CIRCUITS & SAFETY (60.0 – 82.5s)
  {
    start: 60.0, end: 67.5,
    chapter: 'CH 4 · CIRCUITS',
    kicker: 'STEP 09 · ONE SHARED PATH',
    headline: `<span class="hl-coral">SERIES</span> CIRCUITS`,
    caption: `In a <strong>Series</strong> circuit, devices share one single loop — if one bulb breaks, the whole circuit shuts off.`,
    subPill: { offset: 3.6, text: 'One break stops every device on the loop' },
  },
  {
    start: 67.5, end: 75.0,
    chapter: 'CH 4 · CIRCUITS',
    kicker: 'STEP 10 · SEPARATE LANES',
    headline: `<span class="hl-green">PARALLEL</span> CIRCUITS`,
    caption: `In a <strong>Parallel</strong> circuit, each device gets its own lane — if one breaks, the rest keep shining bright.`,
    subPill: { offset: 3.4, text: 'Homes are wired in parallel so outlets work independently' },
  },
  {
    start: 75.0, end: 82.5,
    chapter: 'CH 4 · CIRCUITS',
    kicker: 'STEP 11 · ELECTRICAL SAFETY',
    headline: `<span class="hl-coral">SHORT CIRCUITS</span> EXPLAINED`,
    caption: `If wires bypass the bulb with zero resistance, electrons rush too fast — heating the wire dangerously hot.`,
    subPill: { offset: 3.0, text: 'Circuit breakers trip automatically to prevent fires' },
  },

  // CHAPTER 5: DC, AC & POWER GRID (82.5 – 120.0s)
  {
    start: 82.5, end: 90.0,
    chapter: 'CH 5 · DC, AC & GRID',
    kicker: 'STEP 12 · BATTERY POWER',
    headline: `<span class="hl-gold">DIRECT</span> CURRENT (DC)`,
    caption: `Batteries produce <strong class="hl-gold">Direct Current (DC)</strong> — electrons march steadily in one single direction.`,
    subPill: { offset: 2.8, text: 'Powers phones, laptops, EVs, and solar panels' },
  },
  {
    start: 90.0, end: 97.5,
    chapter: 'CH 5 · DC, AC & GRID',
    kicker: 'STEP 13 · WALL OUTLET POWER',
    headline: `<span class="hl-cyan">ALTERNATING</span> CURRENT (AC)`,
    caption: `Wall outlets use <strong class="hl-cyan">Alternating Current (AC)</strong> — electrons wiggle back and forth 50–60 times every second.`,
    subPill: { offset: 2.8, text: 'Back-and-forth motion still heats bulbs & runs motors!' },
  },
  {
    start: 97.5, end: 105.0,
    chapter: 'CH 5 · DC, AC & GRID',
    kicker: 'STEP 14 · GENERATING POWER',
    headline: `HOW <span class="hl-gold">GENERATORS</span> WORK`,
    caption: `Spinning a <strong>magnet</strong> inside a coil of copper wire pushes electrons into motion — creating electricity.`,
    subPill: { offset: 2.8, text: 'Wind turbines, hydro dams & steam plants all spin magnets' },
  },
  {
    start: 105.0, end: 112.5,
    chapter: 'CH 5 · DC, AC & GRID',
    kicker: 'STEP 15 · THE POWER GRID',
    headline: `FROM PLANT TO <span class="hl-gold">YOUR HOME</span>`,
    caption: `<strong>Transformers</strong> boost voltage to cross cities with less loss, then step it safely down for your wall outlets.`,
    subPill: { offset: 2.8, text: 'High voltage for travel · Safe voltage for home' },
  },
  {
    start: 112.5, end: 120.0,
    chapter: 'RECAP',
    kicker: 'YOU GOT THE BASICS!',
    headline: `THE <span class="hl-cyan">3 KEYS</span> OF ELECTRICITY`,
    caption: `From tiny atoms to spinning generators — electricity is simply <strong>electrons pushed in a loop to do work</strong>.`,
    subPill: null,
  },
];

// ---------------------------------------------------------------------------
// DOM & 3D-Projected Callouts
// ---------------------------------------------------------------------------
const chapterLabelEl = document.getElementById('chapter-label');
const progressFill = document.getElementById('progress-fill');
const kickerEl = document.getElementById('kicker');
const headlineEl = document.getElementById('headline');
const headlineWrap = document.getElementById('headline-wrap');
const captionCard = document.getElementById('caption-card');
const captionTextEl = document.getElementById('caption-text');
const subPillEl = document.getElementById('sub-pill');
const footerNoteEl = document.getElementById('footer-note');
const summaryOverlayEl = document.getElementById('summary-overlay');
const sumItems = [document.getElementById('sum-1'), document.getElementById('sum-2'), document.getElementById('sum-3')];
const calloutsRoot = document.getElementById('callouts');
const leaderSvg = document.getElementById('leader-svg');

const calloutEls = Array.from({ length: 3 }, () => {
  const el = document.createElement('div');
  el.className = 'callout cyan';
  el.innerHTML = `<span class="callout-dot"></span><span class="callout-label"></span>`;
  el.style.opacity = '0';
  calloutsRoot.appendChild(el);
  return el;
});

function projectToScreen(worldVec3) {
  const v = worldVec3.clone().project(camera);
  return {
    x: (v.x * 0.5 + 0.5) * WIDTH,
    y: (-v.y * 0.5 + 0.5) * HEIGHT,
  };
}

function updateOverlays(t, activeCallouts) {
  progressFill.style.width = `${clamp((t / DURATION) * 100, 0, 100).toFixed(2)}%`;

  let beat = BEATS[BEATS.length - 1];
  for (const b of BEATS) {
    if (t >= b.start && t < b.end) {
      beat = b;
      break;
    }
  }

  const fadeIn = smoothstep(beat.start, beat.start + 0.5, t);
  const fadeOut = beat.end < DURATION ? 1 - smoothstep(beat.end - 0.42, beat.end, t) : 1;
  const vis = fadeIn * fadeOut;

  chapterLabelEl.textContent = beat.chapter;
  kickerEl.textContent = beat.kicker;
  headlineEl.innerHTML = beat.headline;
  headlineWrap.style.opacity = vis.toFixed(3);
  headlineWrap.style.transform = `translateY(${((1 - easeOutCubic(fadeIn)) * 16).toFixed(1)}px)`;

  const capIn = smoothstep(beat.start + 0.3, beat.start + 0.85, t);
  const capVis = capIn * fadeOut;
  captionTextEl.innerHTML = beat.caption;
  captionCard.style.opacity = capVis.toFixed(3);
  captionCard.style.transform = `translateY(${((1 - easeOutCubic(capIn)) * 20).toFixed(1)}px)`;

  if (beat.subPill) {
    const spStart = beat.start + beat.subPill.offset;
    const spIn = smoothstep(spStart, spStart + 0.5, t);
    const spVis = spIn * fadeOut;
    subPillEl.textContent = beat.subPill.text;
    subPillEl.style.opacity = spVis.toFixed(3);
    subPillEl.style.transform = `translateY(${((1 - easeOutCubic(spIn)) * 12).toFixed(1)}px)`;
  } else {
    subPillEl.style.opacity = '0';
  }

  // Final Beat 16 Summary Cards (staggered entrance!)
  if (t >= 112.5) {
    const localR = t - 112.5;
    summaryOverlayEl.style.opacity = smoothstep(0.2, 0.7, localR).toFixed(3);
    sumItems.forEach((item, idx) => {
      const p = smoothstep(0.35 + idx * 0.75, 0.95 + idx * 0.75, localR);
      item.style.opacity = p.toFixed(3);
      item.style.transform = `translateY(${((1 - easeOutCubic(p)) * 24).toFixed(1)}px)`;
    });
    const fVis = smoothstep(3.8, 4.6, localR);
    footerNoteEl.textContent = 'Thanks for watching · Electricity 101';
    footerNoteEl.style.opacity = fVis.toFixed(3);
  } else {
    summaryOverlayEl.style.opacity = '0';
    footerNoteEl.style.opacity = '0';
  }

  // Render 3D-tracked callouts & crisp SVG leader lines
  let svgHtml = '';
  for (let i = 0; i < calloutEls.length; i++) {
    const el = calloutEls[i];
    const c = activeCallouts[i];
    if (!c || c.opacity <= 0.01) {
      el.style.opacity = '0';
      continue;
    }
    const anchor = projectToScreen(c.worldPos);
    const lx = clamp(anchor.x + c.offsetX, 235, WIDTH - 235);
    const ly = clamp(anchor.y + c.offsetY, 405, 1255);

    el.className = `callout ${c.theme}`;
    el.querySelector('.callout-label').textContent = c.label;
    el.style.left = `${lx.toFixed(1)}px`;
    el.style.top = `${ly.toFixed(1)}px`;
    el.style.opacity = c.opacity.toFixed(3);

    const strokeColor =
      c.theme === 'coral' ? '#fb7185'
      : c.theme === 'gold' ? '#fbbf24'
      : c.theme === 'green' ? '#4ade80'
      : '#38bdf8';

    svgHtml += `
      <g opacity="${c.opacity.toFixed(3)}">
        <line x1="${anchor.x.toFixed(1)}" y1="${anchor.y.toFixed(1)}" x2="${lx.toFixed(1)}" y2="${ly.toFixed(1)}"
              stroke="${strokeColor}" stroke-width="2.5" stroke-dasharray="6 6" opacity="0.85" />
        <circle cx="${anchor.x.toFixed(1)}" cy="${anchor.y.toFixed(1)}" r="6" fill="${strokeColor}" />
        <circle cx="${anchor.x.toFixed(1)}" cy="${anchor.y.toFixed(1)}" r="12" fill="none" stroke="${strokeColor}" stroke-width="2" opacity="0.45" />
      </g>
    `;
  }
  leaderSvg.innerHTML = svgHtml;
}

// ===========================================================================
// Master Deterministic 2-Minute Timeline
// ===========================================================================
function hideAllScenes() {
  atomGroup.visible = false;
  wireSectionGroup.visible = false;
  circuitGroup.visible = false;
  voltageCompareScene.group.visible = false;
  resistanceScene.group.visible = false;
  conductorInsulatorScene.group.visible = false;
  switchScene.group.visible = false;
  seriesScene.group.visible = false;
  parallelScene.group.visible = false;
  shortCircuitScene.group.visible = false;
  dcAcScene.group.visible = false;
  generatorScene.group.visible = false;
  powerGridScene.group.visible = false;
}

function updateScene(t) {
  const activeCallouts = [];
  hideAllScenes();

  const camPos = new THREE.Vector3(0, 0.8, 13.0);
  const camLook = new THREE.Vector3(0, 0.2, 0);

  // -------------------------------------------------------------------------
  // BEAT 1 (0.0 – 7.5s): 3D COPPER ATOM
  // -------------------------------------------------------------------------
  if (t < 7.5) {
    const localT = t;
    atomGroup.visible = true;
    const scaleIn = lerp(0.86, 1.0, easeOutCubic(clamp(localT / 1.2, 0, 1)));
    const scaleOut = lerp(1.0, 0.35, smoothstep(6.8, 7.5, localT));
    atomGroup.scale.setScalar(scaleIn * scaleOut);
    atomGroup.position.set(0, 0.42, 0);
    atomGroup.rotation.y = localT * 0.19;
    atomGroup.rotation.x = Math.sin(localT * 0.34) * 0.08;

    nucleusGroup.rotation.y = -localT * 0.36;
    nucleusGroup.rotation.x = localT * 0.24;

    const trackedElectronWorld = new THREE.Vector3();
    for (let i = 0; i < atomElectrons.length; i++) {
      const ae = atomElectrons[i];
      const ang = ae.baseAngle + localT * ae.speed;
      ae.eMesh.position.set(Math.cos(ang) * ae.radius, Math.sin(ang) * ae.radius, 0);
      ae.trail.rotation.z = ang;
      if (i === 2) {
        ae.eMesh.updateWorldMatrix(true, false);
        ae.eMesh.getWorldPosition(trackedElectronWorld);
      }
    }

    const u = easeInOutCubic(localT / 7.5);
    camPos.set(lerp(-0.35, 0.30, u), lerp(0.55, 0.38, u), lerp(11.4, 9.8, u));
    camLook.set(0, 0.12, 0);

    const nucOp = smoothstep(1.4, 2.1, localT) * (1 - smoothstep(6.6, 7.2, localT));
    const elecOp = smoothstep(2.4, 3.1, localT) * (1 - smoothstep(6.6, 7.2, localT));
    activeCallouts.push({ worldPos: new THREE.Vector3(0, 0.42, 0.42), offsetX: -245, offsetY: -225, label: 'Nucleus (+)', theme: 'coral', opacity: nucOp });
    activeCallouts.push({ worldPos: trackedElectronWorld, offsetX: 165, offsetY: 160, label: 'Electrons (−)', theme: 'cyan', opacity: elecOp });
  }

  // -------------------------------------------------------------------------
  // BEAT 2 (7.5 – 15.0s): CUTAWAY COPPER WIRE
  // -------------------------------------------------------------------------
  else if (t < 15.0) {
    const localT = t - 7.5;
    wireSectionGroup.visible = true;
    const s = lerp(0.54, 0.74, easeOutCubic(clamp(localT / 0.85, 0, 1))) * lerp(1.0, 0.48, smoothstep(6.8, 7.5, localT));
    wireSectionGroup.scale.setScalar(s);
    wireSectionGroup.position.set(0, 0.48, 0);
    wireSectionGroup.rotation.y = lerp(-0.24, 0.18, easeInOutCubic(localT / 7.5));
    wireSectionGroup.rotation.x = 0.14 + Math.sin(localT * 0.45) * 0.03;
    wireSectionGroup.rotation.z = -0.08;

    for (const ion of copperIons) {
      ion.mesh.position.set(
        ion.base.x + Math.sin(t * 3.5 + ion.phase) * 0.022,
        ion.base.y + Math.cos(t * 3.9 + ion.phase) * 0.022,
        ion.base.z + Math.sin(t * 3.2 + ion.phase * 1.3) * 0.022
      );
    }

    const heroFreeElecPos = new THREE.Vector3();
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

    const u = easeInOutCubic(localT / 7.5);
    camPos.set(lerp(-0.45, 0.45, u), lerp(0.55, 0.42, u), lerp(11.2, 10.0, u));
    camLook.set(0, 0.15, 0);

    const lblOp = smoothstep(0.8, 1.5, localT) * (1 - smoothstep(6.6, 7.2, localT));
    const sampleIonWorld = new THREE.Vector3();
    copperIons[2].mesh.updateWorldMatrix(true, false);
    copperIons[2].mesh.getWorldPosition(sampleIonWorld);
    activeCallouts.push({ worldPos: sampleIonWorld, offsetX: -75, offsetY: -245, label: 'Copper Atoms', theme: 'coral', opacity: lblOp });
    activeCallouts.push({ worldPos: heroFreeElecPos, offsetX: 60, offsetY: 245, label: 'Free Electrons (−)', theme: 'cyan', opacity: lblOp });
  }

  // -------------------------------------------------------------------------
  // BEATS 3 & 4 (15.0 – 30.0s): ADD A BATTERY + POWERING A LIGHT BULB
  // -------------------------------------------------------------------------
  else if (t < 30.0) {
    const localT = t - 15.0; // 0..15s
    circuitGroup.visible = true;
    const cs = lerp(0.76, 0.96, easeOutCubic(clamp(localT / 0.85, 0, 1))) * lerp(1.0, 0.85, smoothstep(14.3, 15.0, localT));
    circuitGroup.scale.setScalar(cs);
    circuitGroup.position.set(-0.34, 0.72, 0);
    circuitGroup.rotation.y = lerp(-0.18, 0.14, easeInOutCubic(localT / 15.0));
    circuitGroup.rotation.x = 0.11;

    // Battery switches ON smoothly at localT = 1.6s (t = 16.6s)
    const powerOn = smoothstep(1.5, 2.6, localT);
    heroBatt.setPulse(powerOn, t);
    chevronMat.opacity = smoothstep(2.1, 3.0, localT) * (1 - smoothstep(7.8, 8.6, localT)) * 0.72;
    heroLowerWire.coreMat.opacity = lerp(0.08, 0.34, powerOn);
    heroUpperWire.coreMat.opacity = lerp(0.08, 0.34, powerOn);

    // 1/3 slower, super readable electron flow speed!
    const flowTime = Math.max(0, localT - 1.6);
    const flowSpeed = 0.098;
    const rampDur = 1.4;
    const distance = flowTime < rampDur
      ? (0.5 * flowSpeed * flowTime * flowTime) / rampDur
      : 0.5 * flowSpeed * rampDur + flowSpeed * (flowTime - rampDur);

    for (const ce of circuitElectrons) {
      const u = (ce.u0 + distance) % 1.0;
      const p = fullElectronCurve.getPointAt(u);
      const inside = p.x < -1.45 && p.y > -1.42 && p.y < 0.92;
      ce.mesh.visible = !inside;
      const jitterAmt = (1 - powerOn) * 0.04;
      ce.mesh.position.set(
        p.x + Math.sin(t * 5.2 + ce.jitterSeed) * jitterAmt,
        p.y + Math.cos(t * 5.6 + ce.jitterSeed) * jitterAmt,
        p.z + Math.sin(t * 4.8 + ce.jitterSeed) * jitterAmt
      );
      ce.mesh.userData.spriteMat.opacity = lerp(0.75, 1.0, powerOn);
    }

    // Bulb heats up smoothly between localT = 6.2s and 9.8s (t = 21.2s -> 24.8s)
    const heat = easeInOutCubic(clamp((localT - 6.2) / 3.4, 0, 1));
    heroBulb.setHeat(heat, t);

    if (localT < 7.5) {
      const u = easeInOutCubic(localT / 7.5);
      camPos.set(lerp(-0.2, 0.15, u), lerp(1.15, 0.95, u), lerp(14.8, 13.8, u));
      camLook.set(0.0, 0.22, 0);
    } else {
      const u = easeInOutCubic((localT - 7.5) / 7.5);
      camPos.set(lerp(0.15, 0.85, u), lerp(0.95, 0.82, u), lerp(13.8, 11.4, u));
      camLook.set(lerp(0.0, 0.48, u), lerp(0.22, 0.35, u), 0);
    }

    circuitGroup.updateWorldMatrix(true, true);
    if (localT < 7.5) {
      const op3 = smoothstep(1.2, 2.0, localT) * (1 - smoothstep(6.7, 7.3, localT));
      const plusWorld = new THREE.Vector3(0, 1.35, 0).applyMatrix4(heroBatt.group.matrixWorld);
      const minusWorld = new THREE.Vector3(0, -1.25, 0).applyMatrix4(heroBatt.group.matrixWorld);
      activeCallouts.push({ worldPos: plusWorld, offsetX: 165, offsetY: -120, label: '+ Attracts', theme: 'coral', opacity: op3 });
      activeCallouts.push({ worldPos: minusWorld, offsetX: 190, offsetY: 110, label: '− Pushes Electrons', theme: 'cyan', opacity: op3 });
    } else {
      const op4 = smoothstep(8.0, 8.8, localT) * (1 - smoothstep(14.2, 14.8, localT));
      const filWorld = new THREE.Vector3(0, 1.05, 0.1).applyMatrix4(heroBulb.group.matrixWorld);
      const lowWireWorld = new THREE.Vector3(-0.35, -2.08, 0).applyMatrix4(circuitGroup.matrixWorld);
      activeCallouts.push({ worldPos: filWorld, offsetX: -185, offsetY: -225, label: 'Hot Filament Glows', theme: 'gold', opacity: op4 });
      activeCallouts.push({ worldPos: lowWireWorld, offsetX: 15, offsetY: -115, label: 'Electric Current', theme: 'cyan', opacity: op4 });
    }
  }

  // -------------------------------------------------------------------------
  // BEAT 5 (30.0 – 37.5s): VOLTAGE VS CURRENT (1.5V vs 3.0V Stacked)
  // -------------------------------------------------------------------------
  else if (t < 37.5) {
    const localT = t - 30.0;
    voltageCompareScene.group.visible = true;
    const s = lerp(0.84, 1.0, easeOutCubic(clamp(localT / 0.7, 0, 1)));
    voltageCompareScene.group.scale.setScalar(s);
    voltageCompareScene.group.position.set(0, 0.35, 0);
    camPos.set(0, 0.65, 14.8);
    camLook.set(0, 0.18, 0);
    voltageCompareScene.update(t, localT, activeCallouts);
  }

  // -------------------------------------------------------------------------
  // BEAT 6 (37.5 – 45.0s): WHAT IS RESISTANCE? (Resistor Bottleneck)
  // -------------------------------------------------------------------------
  else if (t < 45.0) {
    const localT = t - 37.5;
    resistanceScene.group.visible = true;
    const s = lerp(0.82, 0.92, easeOutCubic(clamp(localT / 0.7, 0, 1)));
    resistanceScene.group.scale.setScalar(s);
    const u = easeInOutCubic(localT / 7.5);
    camPos.set(lerp(-0.4, 0.4, u), 0.75, lerp(11.8, 10.6, u));
    camLook.set(0, 0.25, 0);
    resistanceScene.update(t, localT, activeCallouts);
  }

  // -------------------------------------------------------------------------
  // BEAT 7 (45.0 – 52.5s): CONDUCTORS VS INSULATORS
  // -------------------------------------------------------------------------
  else if (t < 52.5) {
    const localT = t - 45.0;
    conductorInsulatorScene.group.visible = true;
    const s = lerp(0.80, 0.90, easeOutCubic(clamp(localT / 0.7, 0, 1)));
    conductorInsulatorScene.group.scale.setScalar(s);
    conductorInsulatorScene.group.position.set(0, 0.38, 0);
    camPos.set(0, 0.65, 13.6);
    camLook.set(0, 0.20, 0);
    conductorInsulatorScene.update(t, localT, activeCallouts);
  }

  // -------------------------------------------------------------------------
  // BEAT 8 (52.5 – 60.0s): OPEN VS CLOSED CIRCUIT (Toggle Switch)
  // -------------------------------------------------------------------------
  else if (t < 60.0) {
    const localT = t - 52.5;
    switchScene.group.visible = true;
    camPos.set(0, 1.05, 14.2);
    camLook.set(0, 0.22, 0);
    switchScene.update(t, localT, activeCallouts);
  }

  // -------------------------------------------------------------------------
  // BEAT 9 (60.0 – 67.5s): SERIES CIRCUIT
  // -------------------------------------------------------------------------
  else if (t < 67.5) {
    const localT = t - 60.0;
    seriesScene.group.visible = true;
    camPos.set(0, 1.0, 14.6);
    camLook.set(0.05, 0.25, 0);
    seriesScene.update(t, localT, activeCallouts);
  }

  // -------------------------------------------------------------------------
  // BEAT 10 (67.5 – 75.0s): PARALLEL CIRCUIT
  // -------------------------------------------------------------------------
  else if (t < 75.0) {
    const localT = t - 67.5;
    parallelScene.group.visible = true;
    camPos.set(0, 1.0, 14.8);
    camLook.set(0.05, 0.25, 0);
    parallelScene.update(t, localT, activeCallouts);
  }

  // -------------------------------------------------------------------------
  // BEAT 11 (75.0 – 82.5s): SHORT CIRCUIT DANGER
  // -------------------------------------------------------------------------
  else if (t < 82.5) {
    const localT = t - 75.0;
    shortCircuitScene.group.visible = true;
    camPos.set(0, 1.0, 14.2);
    camLook.set(0, 0.22, 0);
    shortCircuitScene.update(t, localT, activeCallouts);
  }

  // -------------------------------------------------------------------------
  // BEATS 12 & 13 (82.5 – 97.5s): DC vs AC
  // -------------------------------------------------------------------------
  else if (t < 97.5) {
    const isAC = t >= 90.0;
    const localT = isAC ? t - 90.0 : t - 82.5;
    dcAcScene.group.visible = true;
    camPos.set(0, 1.05, 15.0);
    camLook.set(0.05, 0.35, 0);
    dcAcScene.update(t, localT, isAC, activeCallouts);
  }

  // -------------------------------------------------------------------------
  // BEAT 14 (97.5 – 105.0s): SPINNING MAGNET GENERATOR
  // -------------------------------------------------------------------------
  else if (t < 105.0) {
    const localT = t - 97.5;
    generatorScene.group.visible = true;
    const u = easeInOutCubic(localT / 7.5);
    camPos.set(lerp(-0.4, 0.4, u), 0.78, lerp(15.8, 14.6, u));
    camLook.set(0, -0.15, 0);
    generatorScene.update(t, localT, activeCallouts);
  }

  // -------------------------------------------------------------------------
  // BEAT 15 (105.0 – 112.5s): POWER PLANT TO YOUR HOME DIORAMA
  // -------------------------------------------------------------------------
  else if (t < 112.5) {
    const localT = t - 105.0;
    powerGridScene.group.visible = true;
    const u = easeInOutCubic(localT / 7.5);
    camPos.set(lerp(-0.4, 0.4, u), 1.35, lerp(18.2, 16.8, u));
    camLook.set(0, 0.05, 0);
    powerGridScene.update(t, localT, activeCallouts);
  }

  // -------------------------------------------------------------------------
  // BEAT 16 (112.5 – 120.0s): GRAND FINALE RECAP (Ambient Glowing Atom + Cards)
  // -------------------------------------------------------------------------
  else {
    const localT = t - 112.5;
    atomGroup.visible = true;
    atomGroup.scale.setScalar(1.32);
    atomGroup.position.set(0, 0.4, -2.5);
    atomGroup.rotation.y = localT * 0.22;
    atomGroup.rotation.x = 0.15;
    nucleusGroup.rotation.y = -localT * 0.3;
    for (const ae of atomElectrons) {
      const ang = ae.baseAngle + localT * ae.speed;
      ae.eMesh.position.set(Math.cos(ang) * ae.radius, Math.sin(ang) * ae.radius, 0);
      ae.trail.rotation.z = ang;
    }
    camPos.set(0, 0.4, 10.5);
    camLook.set(0, 0.2, 0);
  }

  camera.position.copy(camPos);
  camera.lookAt(camLook);
  camera.updateMatrixWorld();

  updateOverlays(t, activeCallouts);
}

window.renderAtTime = (t) => {
  updateScene(t);
  renderer.render(scene, camera);
};

window.renderAtTime(0);
