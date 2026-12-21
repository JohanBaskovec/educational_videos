import * as THREE from '/node_modules/three/build/three.module.js';

// ---------------------------------------------------------------------------
// Math & Easing Helpers
// ---------------------------------------------------------------------------
export const clamp = (x, a, b) => Math.max(a, Math.min(b, x));
export const lerp = (a, b, t) => a + (b - a) * t;
export const smoothstep = (e0, e1, x) => {
  const t = clamp((x - e0) / (e1 - e0), 0, 1);
  return t * t * (3 - 2 * t);
};
export const easeOutCubic = (x) => 1 - Math.pow(1 - clamp(x, 0, 1), 3);
export const easeInOutCubic = (x) => {
  const t = clamp(x, 0, 1);
  return t < 0.5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2;
};

export function seededRandom(seed) {
  let s = seed >>> 0;
  return () => {
    s = (s * 1664525 + 1013904223) >>> 0;
    return s / 4294967296;
  };
}

// ---------------------------------------------------------------------------
// Studio Environment Map (Crisp Metallic & Glass Reflections)
// ---------------------------------------------------------------------------
export function createStudioEnvMap(renderer) {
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
    const mat = new THREE.MeshBasicMaterial({
      color: new THREE.Color(p.color).multiplyScalar(p.intensity),
      side: THREE.DoubleSide,
    });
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

// ---------------------------------------------------------------------------
// Procedural Soft Glow Sprite Textures
// ---------------------------------------------------------------------------
export function makeGlowTexture(innerColor, midColor, outerColor) {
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

export const GLOW_TEX = {
  cyan: makeGlowTexture('rgba(235,252,255,1)', 'rgba(56,189,248,0.75)', 'rgba(14,165,233,0.16)'),
  coral: makeGlowTexture('rgba(255,230,235,0.95)', 'rgba(251,113,133,0.68)', 'rgba(244,63,94,0.14)'),
  warm: makeGlowTexture('rgba(255,252,230,1)', 'rgba(255,205,90,0.82)', 'rgba(255,130,20,0.18)'),
  redHot: makeGlowTexture('rgba(255,235,200,1)', 'rgba(255,95,35,0.82)', 'rgba(220,38,38,0.22)'),
};

// ---------------------------------------------------------------------------
// Shared Geometries & Materials
// ---------------------------------------------------------------------------
const electronSphereGeo = new THREE.SphereGeometry(0.09, 18, 18);
const electronCoreMat = new THREE.MeshStandardMaterial({
  color: 0x7dd3fc,
  emissive: 0x0ea5e9,
  emissiveIntensity: 2.0,
  roughness: 0.18,
  metalness: 0.1,
});

export function createElectronMesh(scale = 1.0, glowTex = GLOW_TEX.cyan) {
  const group = new THREE.Group();
  const core = new THREE.Mesh(electronSphereGeo, electronCoreMat);
  core.scale.setScalar(scale);
  group.add(core);

  const spriteMat = new THREE.SpriteMaterial({
    map: glowTex,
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

export const MATERIALS = {
  copperOuter: new THREE.MeshStandardMaterial({
    color: 0xd47942,
    metalness: 0.88,
    roughness: 0.24,
    side: THREE.DoubleSide,
  }),
  copperClip: new THREE.MeshStandardMaterial({
    color: 0xd97745,
    metalness: 0.88,
    roughness: 0.24,
  }),
  wireTranslucent: new THREE.MeshStandardMaterial({
    color: 0xd97745,
    emissive: 0x3a1c0c,
    emissiveIntensity: 0.35,
    transparent: true,
    opacity: 0.34,
    roughness: 0.18,
    metalness: 0.55,
    depthWrite: false,
  }),
  metalTerminal: new THREE.MeshStandardMaterial({
    color: 0xdbeafe,
    metalness: 0.92,
    roughness: 0.18,
  }),
  brass: new THREE.MeshStandardMaterial({
    color: 0xd9a05b,
    metalness: 0.9,
    roughness: 0.24,
  }),
  darkSocket: new THREE.MeshStandardMaterial({
    color: 0x1e293b,
    roughness: 0.45,
    metalness: 0.35,
  }),
  rubberOuter: new THREE.MeshStandardMaterial({
    color: 0x1e2533,
    roughness: 0.85,
    metalness: 0.05,
    side: THREE.DoubleSide,
  }),
};

// ---------------------------------------------------------------------------
// Reusable 3D Studio Floor + Subtle Grid
// ---------------------------------------------------------------------------
export function createStudioFloor(y = -2.25) {
  const g = new THREE.Group();
  const floor = new THREE.Mesh(
    new THREE.PlaneGeometry(26, 26),
    new THREE.MeshStandardMaterial({ color: 0x090f1d, roughness: 0.42, metalness: 0.35 })
  );
  floor.rotation.x = -Math.PI / 2;
  floor.position.y = y;
  g.add(floor);

  const grid = new THREE.GridHelper(22, 24, 0x1e3a5f, 0x111c33);
  grid.position.y = y + 0.01;
  grid.material.transparent = true;
  grid.material.opacity = 0.45;
  g.add(grid);
  return g;
}

// ---------------------------------------------------------------------------
// Reusable 3D Battery Builder
// ---------------------------------------------------------------------------
function makeBatteryTexture(voltageText = '1.5V', subLabel = 'BATTERY', accentColor = '#e7a968') {
  const c = document.createElement('canvas');
  c.width = 1024;
  c.height = 512;
  const ctx = c.getContext('2d');

  const topGrad = ctx.createLinearGradient(0, 0, 1024, 0);
  topGrad.addColorStop(0.0, '#b97335');
  topGrad.addColorStop(0.3, accentColor);
  topGrad.addColorStop(0.55, '#c47c3c');
  topGrad.addColorStop(0.85, '#f0bb7d');
  topGrad.addColorStop(1.0, '#b97335');
  ctx.fillStyle = topGrad;
  ctx.fillRect(0, 0, 1024, 156);

  ctx.fillStyle = '#111827';
  ctx.fillRect(0, 156, 1024, 356);

  ctx.fillStyle = '#fde68a';
  ctx.fillRect(0, 152, 1024, 6);

  const cx = 512;
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';

  ctx.fillStyle = '#fff5f7';
  ctx.font = '900 92px Inter, sans-serif';
  ctx.fillText('+', cx, 84);

  ctx.fillStyle = '#e2e8f0';
  ctx.font = '800 58px Inter, sans-serif';
  ctx.fillText(voltageText, cx, 262);

  ctx.fillStyle = '#64748b';
  ctx.font = '700 28px Inter, sans-serif';
  ctx.fillText(subLabel, cx, 322);

  ctx.fillStyle = '#38bdf8';
  ctx.font = '900 100px Inter, sans-serif';
  ctx.fillText('−', cx, 430);

  const tex = new THREE.CanvasTexture(c);
  tex.colorSpace = THREE.SRGBColorSpace;
  return tex;
}

export function createBattery({ voltageText = '1.5V', subLabel = 'BATTERY', scale = 1.0 } = {}) {
  const group = new THREE.Group();
  const tex = makeBatteryTexture(voltageText, subLabel);
  const body = new THREE.Mesh(
    new THREE.CylinderGeometry(0.62, 0.62, 2.35, 40),
    new THREE.MeshStandardMaterial({ map: tex, roughness: 0.32, metalness: 0.38 })
  );
  body.rotation.y = Math.PI;
  group.add(body);

  const topCap = new THREE.Mesh(new THREE.CylinderGeometry(0.60, 0.62, 0.08, 36), MATERIALS.metalTerminal);
  topCap.position.y = 1.20;
  group.add(topCap);

  const plusNub = new THREE.Mesh(new THREE.CylinderGeometry(0.24, 0.26, 0.22, 28), MATERIALS.metalTerminal);
  plusNub.position.y = 1.33;
  group.add(plusNub);

  const botCap = new THREE.Mesh(new THREE.CylinderGeometry(0.62, 0.60, 0.12, 36), MATERIALS.metalTerminal);
  botCap.position.y = -1.22;
  group.add(botCap);

  const plusRingMat = new THREE.MeshBasicMaterial({ color: 0xfb7185, transparent: true, opacity: 0.0 });
  const plusRing = new THREE.Mesh(new THREE.TorusGeometry(0.38, 0.035, 14, 40), plusRingMat);
  plusRing.rotation.x = Math.PI / 2;
  plusRing.position.y = 1.34;
  group.add(plusRing);

  const minusRingMat = new THREE.MeshBasicMaterial({ color: 0x38bdf8, transparent: true, opacity: 0.0 });
  const minusRing = new THREE.Mesh(new THREE.TorusGeometry(0.54, 0.035, 14, 40), minusRingMat);
  minusRing.rotation.x = Math.PI / 2;
  minusRing.position.y = -1.26;
  group.add(minusRing);

  group.scale.setScalar(scale);
  return {
    group,
    plusRing,
    plusRingMat,
    minusRing,
    minusRingMat,
    setPulse(powerOn, t) {
      const wave = Math.sin(t * 4.5) * 0.5 + 0.5;
      plusRingMat.opacity = powerOn * (0.42 + 0.45 * wave);
      minusRingMat.opacity = powerOn * (0.42 + 0.45 * wave);
      plusRing.scale.setScalar(1.0 + 0.15 * wave * powerOn);
      minusRing.scale.setScalar(1.0 + 0.15 * wave * powerOn);
    },
  };
}

// ---------------------------------------------------------------------------
// Reusable 3D Glass Light Bulb + Dynamic Coiled Tungsten Filament
// ---------------------------------------------------------------------------
const sharedBulbSpline = new THREE.SplineCurve([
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
const sharedBulbGlassGeo = new THREE.LatheGeometry(sharedBulbSpline.getPoints(42), 44);

const sharedFilamentPts = [];
for (let i = 0; i <= 110; i++) {
  const u = i / 110;
  const x = lerp(-0.34, 0.34, u);
  const archY = 0.92 + Math.sin(u * Math.PI) * 0.24;
  const angle = u * 10 * Math.PI * 2;
  const rCoil = 0.068 * Math.sin(u * Math.PI * 0.9 + 0.15);
  sharedFilamentPts.push(new THREE.Vector3(x, archY + Math.cos(angle) * rCoil, Math.sin(angle) * rCoil));
}
const sharedFilamentGeo = new THREE.TubeGeometry(new THREE.CatmullRomCurve3(sharedFilamentPts), 96, 0.022, 8, false);

const leftLeadGeo = new THREE.TubeGeometry(
  new THREE.CatmullRomCurve3([
    new THREE.Vector3(-0.14, -0.25, 0),
    new THREE.Vector3(-0.22, 0.45, 0),
    new THREE.Vector3(-0.34, 0.92, 0),
  ]),
  16,
  0.022,
  8,
  false
);
const rightLeadGeo = new THREE.TubeGeometry(
  new THREE.CatmullRomCurve3([
    new THREE.Vector3(0.14, -0.25, 0),
    new THREE.Vector3(0.22, 0.45, 0),
    new THREE.Vector3(0.34, 0.92, 0),
  ]),
  16,
  0.022,
  8,
  false
);

export function createLightBulb({ scale = 1.0, withPointLight = true } = {}) {
  const group = new THREE.Group();

  const socketBase = new THREE.Mesh(new THREE.CylinderGeometry(0.68, 0.76, 0.56, 36), MATERIALS.darkSocket);
  socketBase.position.y = -1.12;
  group.add(socketBase);

  const screwBase = new THREE.Mesh(new THREE.CylinderGeometry(0.42, 0.40, 0.62, 32), MATERIALS.brass);
  screwBase.position.y = -0.58;
  group.add(screwBase);

  for (let i = 0; i < 4; i++) {
    const thread = new THREE.Mesh(new THREE.TorusGeometry(0.42, 0.032, 10, 32), MATERIALS.brass);
    thread.rotation.x = Math.PI / 2;
    thread.position.y = -0.78 + i * 0.13;
    group.add(thread);
  }

  const glassMat = new THREE.MeshStandardMaterial({
    color: 0xeef6ff,
    transparent: true,
    opacity: 0.21,
    roughness: 0.08,
    metalness: 0.15,
    envMapIntensity: 1.9,
    depthWrite: false,
  });
  const glass = new THREE.Mesh(sharedBulbGlassGeo, glassMat);
  group.add(glass);

  const glassStem = new THREE.Mesh(
    new THREE.CylinderGeometry(0.11, 0.18, 0.72, 18),
    new THREE.MeshStandardMaterial({ color: 0xcbd5e1, transparent: true, opacity: 0.35, roughness: 0.15 })
  );
  glassStem.position.y = 0.08;
  group.add(glassStem);

  const leadMat = new THREE.MeshStandardMaterial({ color: 0x94a3b8, metalness: 0.85, roughness: 0.25 });
  group.add(new THREE.Mesh(leftLeadGeo, leadMat));
  group.add(new THREE.Mesh(rightLeadGeo, leadMat));

  const filamentMat = new THREE.MeshStandardMaterial({
    color: 0x64748b,
    emissive: 0xff6b00,
    emissiveIntensity: 0.0,
    metalness: 0.7,
    roughness: 0.3,
  });
  const filament = new THREE.Mesh(sharedFilamentGeo, filamentMat);
  group.add(filament);

  const innerGlowMat = new THREE.SpriteMaterial({
    map: GLOW_TEX.warm,
    transparent: true,
    blending: THREE.AdditiveBlending,
    depthWrite: false,
    opacity: 0.0,
  });
  const innerGlow = new THREE.Sprite(innerGlowMat);
  innerGlow.position.set(0, 1.08, 0);
  innerGlow.scale.setScalar(2.2);
  group.add(innerGlow);

  const outerGlowMat = new THREE.SpriteMaterial({
    map: GLOW_TEX.warm,
    transparent: true,
    blending: THREE.AdditiveBlending,
    depthWrite: false,
    opacity: 0.0,
  });
  const outerGlow = new THREE.Sprite(outerGlowMat);
  outerGlow.position.set(0, 1.08, 0);
  outerGlow.scale.setScalar(5.0);
  group.add(outerGlow);

  // Tiny "broken filament" X marker sprite (shown when bulb burns out in Series/Parallel scenes!)
  const breakSparkMat = new THREE.SpriteMaterial({
    map: GLOW_TEX.coral,
    transparent: true,
    blending: THREE.AdditiveBlending,
    depthWrite: false,
    opacity: 0,
  });
  const breakSpark = new THREE.Sprite(breakSparkMat);
  breakSpark.position.set(0, 1.12, 0.1);
  breakSpark.scale.setScalar(1.3);
  group.add(breakSpark);

  let light = null;
  if (withPointLight) {
    light = new THREE.PointLight(0xffcb6b, 0, 16, 1.6);
    light.position.set(0, 1.1, 0.25);
    group.add(light);
  }

  group.scale.setScalar(scale);

  const coldCol = new THREE.Color(0x64748b);
  const hotCol = new THREE.Color(0xfff5d6);
  const emberCol = new THREE.Color(0xff5a00);
  const incandCol = new THREE.Color(0xffcf66);

  return {
    group,
    filament,
    setHeat(heat, t = 0, broken = false) {
      const h = broken ? 0 : clamp(heat, 0, 1.25);
      const flicker = 1.0 + Math.sin(t * 9.0) * 0.025 * Math.min(h, 1);

      filament.visible = !broken;
      filamentMat.color.copy(coldCol).lerp(hotCol, Math.min(h, 1));
      filamentMat.emissive.copy(emberCol).lerp(incandCol, smoothstep(0.25, 1.0, Math.min(h, 1)));
      filamentMat.emissiveIntensity = h * 5.0 * flicker;

      innerGlowMat.opacity = Math.min(h * 0.72, 0.92) * flicker;
      innerGlow.scale.setScalar(lerp(1.0, 2.35, Math.min(h, 1.2)) * flicker);
      outerGlowMat.opacity = Math.min(h * 0.50, 0.68) * flicker;
      outerGlow.scale.setScalar(lerp(2.2, 5.4, Math.min(h, 1.2)) * flicker);
      glassMat.opacity = lerp(0.20, 0.28, Math.min(h, 1));
      if (light) light.intensity = h * 18.0 * flicker;
    },
    setBreakFlash(intensity) {
      breakSparkMat.opacity = clamp(intensity, 0, 1);
      breakSpark.scale.setScalar(lerp(0.5, 2.2, clamp(intensity, 0, 1)));
    },
  };
}

// ---------------------------------------------------------------------------
// Helper: Add translucent copper wire tube + thin cyan glowing core
// ---------------------------------------------------------------------------
export function addWireSegment(parent, points, radius = 0.13, segments = 64) {
  const curve = new THREE.CatmullRomCurve3(points);
  const outer = new THREE.Mesh(new THREE.TubeGeometry(curve, segments, radius, 16, false), MATERIALS.wireTranslucent);
  const coreMat = new THREE.MeshBasicMaterial({ color: 0x38bdf8, transparent: true, opacity: 0.24 });
  const core = new THREE.Mesh(new THREE.TubeGeometry(curve, segments, radius * 0.22, 8, false), coreMat);
  parent.add(outer);
  parent.add(core);
  return { curve, outer, core, coreMat };
}
