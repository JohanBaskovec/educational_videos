import * as THREE from '/node_modules/three/build/three.module.js';
import {
  clamp,
  lerp,
  smoothstep,
  easeOutCubic,
  easeInOutCubic,
  seededRandom,
  GLOW_TEX,
  MATERIALS,
  createElectronMesh,
  createBattery,
  createLightBulb,
  createStudioFloor,
  addWireSegment,
} from './helpers.mjs';

// ===========================================================================
// SCENE 5: VOLTAGE VS CURRENT (Stacked 1.5V Top vs 3.0V Bottom)
// ===========================================================================
export function buildVoltageCompareScene() {
  const group = new THREE.Group();
  group.visible = false;

  function buildMiniCircuit(yOffset, voltageText, isDouble, electronCount) {
    const sub = new THREE.Group();
    sub.position.set(-0.2, yOffset, 0);
    group.add(sub);

    const batt1 = createBattery({ voltageText: '1.5V', subLabel: isDouble ? 'CELL 1' : '1× CELL', scale: 0.62 });
    batt1.group.position.set(-1.75, 0, 0);
    sub.add(batt1.group);

    let batt2 = null;
    if (isDouble) {
      batt1.group.position.set(-2.22, 0, 0);
      batt2 = createBattery({ voltageText: '1.5V', subLabel: 'CELL 2', scale: 0.62 });
      batt2.group.position.set(-1.26, 0, 0);
      sub.add(batt2.group);

      // Series jumper bar linking Cell 1 (+) to Cell 2 (-)
      const jumper = new THREE.Mesh(
        new THREE.CylinderGeometry(0.055, 0.055, 1.85, 12),
        MATERIALS.copperOuter
      );
      jumper.position.set(-1.74, 0.0, -0.35);
      jumper.rotation.z = -0.52;
      sub.add(jumper);
    }

    const bulb = createLightBulb({ scale: 0.62, withPointLight: true });
    bulb.group.position.set(1.55, -0.18, 0);
    sub.add(bulb.group);

    const bxLeft = isDouble ? -2.22 : -1.75;
    const bxRight = isDouble ? -1.32 : -1.75;

    // Lower wire from battery (-) to bulb left
    addWireSegment(sub, [
      new THREE.Vector3(bxLeft, -0.82, 0),
      new THREE.Vector3(bxLeft, -1.16, 0),
      new THREE.Vector3(0.0, -1.16, 0),
      new THREE.Vector3(1.36, -1.14, 0),
      new THREE.Vector3(1.38, -0.78, 0),
    ], 0.095, 48);

    // Upper wire from bulb right back to battery (+)
    addWireSegment(sub, [
      new THREE.Vector3(1.74, -0.78, 0),
      new THREE.Vector3(2.26, -0.72, 0),
      new THREE.Vector3(2.38, 0.96, 0),
      new THREE.Vector3(0.2, 1.24, 0),
      new THREE.Vector3(bxRight, 1.22, 0),
      new THREE.Vector3(bxRight, 0.78, 0),
    ], 0.095, 56);

    const loopCurve = new THREE.CatmullRomCurve3([
      new THREE.Vector3(bxLeft, -0.85, 0),
      new THREE.Vector3(bxLeft, -1.16, 0),
      new THREE.Vector3(0.0, -1.16, 0),
      new THREE.Vector3(1.36, -1.14, 0),
      new THREE.Vector3(1.38, -0.15, 0),
      new THREE.Vector3(1.55, 0.48, 0),
      new THREE.Vector3(1.74, -0.15, 0),
      new THREE.Vector3(1.88, -0.78, 0),
      new THREE.Vector3(2.28, -0.72, 0),
      new THREE.Vector3(2.38, 0.96, 0),
      new THREE.Vector3(0.2, 1.24, 0),
      new THREE.Vector3(bxRight, 1.22, 0),
      new THREE.Vector3(bxRight, 0.78, 0),
      new THREE.Vector3(bxLeft, 0.0, 0),
    ], true, 'catmullrom', 0.2);

    const electrons = [];
    for (let i = 0; i < electronCount; i++) {
      const e = createElectronMesh(0.72);
      sub.add(e);
      electrons.push({ mesh: e, u0: i / electronCount });
    }

    return { sub, batt1, batt2, bulb, loopCurve, electrons, bxLeft, bxRight };
  }

  const topC = buildMiniCircuit(1.82, '1.5V', false, 18);
  const botC = buildMiniCircuit(-1.12, '3.0V', true, 26);

  // Subtle horizontal glowing divider between the two circuits
  const divLine = new THREE.Mesh(
    new THREE.BoxGeometry(5.6, 0.025, 0.02),
    new THREE.MeshBasicMaterial({ color: 0x334155, transparent: true, opacity: 0.7 })
  );
  divLine.position.set(0, 0.34, 0);
  group.add(divLine);

  return {
    group,
    update(t, localT, callouts) {
      group.rotation.y = lerp(-0.14, 0.14, easeInOutCubic(localT / 7.5));
      group.rotation.x = 0.08;

      // Top circuit: slow flow, soft dim glow
      const distTop = (localT * 0.095) % 1.0;
      topC.batt1.setPulse(0.65, t);
      topC.bulb.setHeat(0.42 * smoothstep(0.2, 1.2, localT), t);
      for (const e of topC.electrons) {
        const p = topC.loopCurve.getPointAt((e.u0 + distTop) % 1.0);
        const inside = p.x < -1.25 && p.y > -0.78 && p.y < 0.72;
        e.mesh.visible = !inside;
        e.mesh.position.copy(p);
      }

      // Bottom circuit: 2.5x faster flow, bright dazzling glow!
      const distBot = (localT * 0.24) % 1.0;
      botC.batt1.setPulse(1.0, t * 1.4);
      if (botC.batt2) botC.batt2.setPulse(1.0, t * 1.4);
      botC.bulb.setHeat(1.18 * smoothstep(0.4, 1.5, localT), t);
      for (const e of botC.electrons) {
        const p = botC.loopCurve.getPointAt((e.u0 + distBot) % 1.0);
        const inside = p.x < -0.95 && p.y > -0.78 && p.y < 0.72;
        e.mesh.visible = !inside;
        e.mesh.position.copy(p);
      }

      group.updateWorldMatrix(true, true);
      const op = smoothstep(0.6, 1.3, localT) * (1 - smoothstep(6.7, 7.2, localT));
      const topW = new THREE.Vector3(-0.2, 1.25, 0).applyMatrix4(topC.sub.matrixWorld);
      const botW = new THREE.Vector3(-0.2, 1.25, 0).applyMatrix4(botC.sub.matrixWorld);
      callouts.push({ worldPos: topW, offsetX: 15, offsetY: -62, label: '1.5V · Slow Flow · Dim Light', theme: 'cyan', opacity: op });
      callouts.push({ worldPos: botW, offsetX: 15, offsetY: -55, label: '3.0V · Fast Flow · Bright Light', theme: 'gold', opacity: op });
    },
  };
}

// ===========================================================================
// SCENE 6: WHAT IS RESISTANCE? (3D Resistor Bottleneck + Color Bands)
// ===========================================================================
export function buildResistanceScene() {
  const group = new THREE.Group();
  group.visible = false;

  // Wide copper wire left & right entries
  const leftPipe = new THREE.Mesh(
    new THREE.CylinderGeometry(1.1, 1.1, 2.3, 36, 1, true, Math.PI * 0.45, Math.PI * 1.1),
    MATERIALS.copperOuter
  );
  leftPipe.rotation.z = Math.PI / 2;
  leftPipe.position.x = -2.45;
  group.add(leftPipe);

  const rightPipe = new THREE.Mesh(
    new THREE.CylinderGeometry(1.1, 1.1, 2.3, 36, 1, true, Math.PI * 0.45, Math.PI * 1.1),
    MATERIALS.copperOuter
  );
  rightPipe.rotation.z = Math.PI / 2;
  rightPipe.position.x = 2.45;
  group.add(rightPipe);

  // Tapered funnels into the narrow central resistor throat
  // Note: rotation.z = +PI/2 maps local +Y (topRadius) to -X (left) and -Y (bottomRadius) to +X (right)
  const leftCone = new THREE.Mesh(
    new THREE.CylinderGeometry(1.1, 0.48, 0.75, 36, 1, true, Math.PI * 0.45, Math.PI * 1.1),
    MATERIALS.copperOuter
  );
  leftCone.rotation.z = Math.PI / 2;
  leftCone.position.x = -0.95;
  group.add(leftCone);

  const rightCone = new THREE.Mesh(
    new THREE.CylinderGeometry(0.48, 1.1, 0.75, 36, 1, true, Math.PI * 0.45, Math.PI * 1.1),
    MATERIALS.copperOuter
  );
  rightCone.rotation.z = Math.PI / 2;
  rightCone.position.x = 0.95;
  group.add(rightCone);

  // Narrow central resistor body (ceramic beige-amber shell that glows orange-red with heat!)
  const resistorMat = new THREE.MeshStandardMaterial({
    color: 0xb48a64,
    emissive: 0xff3b00,
    emissiveIntensity: 0.4,
    roughness: 0.42,
    metalness: 0.15,
    side: THREE.DoubleSide,
  });
  const resistorCore = new THREE.Mesh(
    new THREE.CylinderGeometry(0.50, 0.50, 1.25, 36, 1, true, Math.PI * 0.45, Math.PI * 1.1),
    resistorMat
  );
  resistorCore.rotation.z = Math.PI / 2;
  group.add(resistorCore);

  // Iconic resistor color bands arching over the top/back
  const bandColors = [0x92400e, 0x111827, 0xef4444, 0xfbbf24];
  bandColors.forEach((col, i) => {
    const band = new THREE.Mesh(
      new THREE.TorusGeometry(0.52, 0.045, 10, 36, Math.PI * 1.05),
      new THREE.MeshStandardMaterial({ color: col, roughness: 0.35, metalness: 0.25 })
    );
    band.rotation.y = Math.PI / 2;
    band.rotation.z = Math.PI * 0.48;
    band.position.x = lerp(-0.42, 0.42, i / 3);
    group.add(band);
  });

  // Obstacles (dense resistor atoms inside the narrow bottleneck!)
  const obsGeo = new THREE.SphereGeometry(0.14, 14, 14);
  const obsMat = new THREE.MeshStandardMaterial({
    color: 0xf97316,
    emissive: 0xea580c,
    emissiveIntensity: 0.85,
    roughness: 0.3,
  });
  const obstacles = [];
  for (let i = 0; i < 8; i++) {
    const m = new THREE.Mesh(obsGeo, obsMat);
    const x = lerp(-0.46, 0.46, i / 7);
    const y = (i % 2 === 0 ? 0.18 : -0.18);
    const z = (i % 3 === 0 ? 0.12 : -0.12);
    m.position.set(x, y, z);
    group.add(m);
    obstacles.push({ mesh: m, base: new THREE.Vector3(x, y, z), phase: i * 1.7 });
  }

  // Warm heat halo around resistor
  const heatGlowMat = new THREE.SpriteMaterial({
    map: GLOW_TEX.redHot,
    transparent: true,
    blending: THREE.AdditiveBlending,
    depthWrite: false,
    opacity: 0.55,
  });
  const heatGlow = new THREE.Sprite(heatGlowMat);
  heatGlow.scale.set(2.8, 2.0, 1);
  group.add(heatGlow);

  // 32 Electrons flowing left -> right, squeezing & crowding through the bottleneck!
  const rand = seededRandom(555);
  const electrons = [];
  for (let i = 0; i < 32; i++) {
    const e = createElectronMesh(0.95);
    group.add(e);
    electrons.push({
      mesh: e,
      u0: i / 32,
      laneY: (rand() - 0.5) * 1.45,
      laneZ: (rand() - 0.5) * 0.9,
      phase: rand() * Math.PI * 2,
    });
  }

  return {
    group,
    update(t, localT, callouts) {
      group.position.set(0, 0.45, 0);
      group.rotation.y = lerp(-0.22, 0.22, easeInOutCubic(localT / 7.5));
      group.rotation.x = 0.15;

      const heatPulse = 0.72 + 0.22 * Math.sin(t * 4.2);
      resistorMat.emissiveIntensity = 0.45 + 0.35 * heatPulse;
      heatGlowMat.opacity = 0.45 + 0.22 * heatPulse;

      for (const ob of obstacles) {
        ob.mesh.position.set(
          ob.base.x + Math.sin(t * 9.0 + ob.phase) * 0.025,
          ob.base.y + Math.cos(t * 10.2 + ob.phase) * 0.025,
          ob.base.z
        );
      }

      // Nonlinear x(u): electrons move slower inside the central resistor bottleneck -> visible crowding!
      for (const e of electrons) {
        const u = (e.u0 + localT * 0.13) % 1.0;
        // Warp u so particles spend more time around x = 0 (bottleneck congestion!)
        const centered = u * 2 - 1; // [-1, 1]
        const x = 3.5 * Math.sign(centered) * Math.pow(Math.abs(centered), 1.45);
        // Funnel radius narrows cleanly near x = 0
        const squeeze = smoothstep(0.65, 1.35, Math.abs(x));
        const rScale = lerp(0.24, 1.0, squeeze);
        const collisionJitter = (1 - squeeze) * 0.12;
        e.mesh.position.set(
          x,
          e.laneY * rScale + Math.sin(t * 12 + e.phase) * collisionJitter,
          e.laneZ * rScale + Math.cos(t * 11 + e.phase) * collisionJitter
        );
      }

      group.updateWorldMatrix(true, true);
      const op = smoothstep(0.6, 1.3, localT) * (1 - smoothstep(6.7, 7.2, localT));
      const wideW = new THREE.Vector3(-2.3, 0.9, 0).applyMatrix4(group.matrixWorld);
      const resW = new THREE.Vector3(0, 0.35, 0.3).applyMatrix4(group.matrixWorld);
      callouts.push({ worldPos: wideW, offsetX: -30, offsetY: -170, label: 'Easy Flow (Copper)', theme: 'cyan', opacity: op });
      callouts.push({ worldPos: resW, offsetX: 80, offsetY: 225, label: 'Resistor · Bottleneck + Heat', theme: 'coral', opacity: op });
    },
  };
}

// ===========================================================================
// SCENE 7: CONDUCTORS VS INSULATORS (Copper Top vs Rubber Bottom)
// ===========================================================================
export function buildConductorInsulatorScene() {
  const group = new THREE.Group();
  group.visible = false;

  // Top: Cutaway Copper Conductor Tube
  const copperGroup = new THREE.Group();
  copperGroup.position.set(0, 1.55, 0);
  group.add(copperGroup);

  const cShell = new THREE.Mesh(
    new THREE.CylinderGeometry(0.95, 0.95, 6.2, 36, 1, true, Math.PI * 0.48, Math.PI * 1.04),
    MATERIALS.copperOuter
  );
  cShell.rotation.z = Math.PI / 2;
  copperGroup.add(cShell);

  const cAtomGeo = new THREE.SphereGeometry(0.2, 16, 16);
  const cAtomMat = new THREE.MeshStandardMaterial({ color: 0xe87b4c, emissive: 0x7c2d12, emissiveIntensity: 0.4, metalness: 0.65, roughness: 0.25 });
  for (let i = 0; i < 6; i++) {
    for (let r = 0; r < 2; r++) {
      const a = new THREE.Mesh(cAtomGeo, cAtomMat);
      a.position.set(lerp(-2.4, 2.4, i / 5), (r - 0.5) * 0.72, -0.15);
      copperGroup.add(a);
    }
  }

  const freeEs = [];
  const rand = seededRandom(777);
  for (let i = 0; i < 18; i++) {
    const e = createElectronMesh(0.85);
    copperGroup.add(e);
    freeEs.push({ mesh: e, u0: i / 18, y: (rand() - 0.5) * 1.05, z: 0.1 + (rand() - 0.5) * 0.45, phase: rand() * 6 });
  }

  // Bottom: Cutaway Matte Rubber Insulator Tube (electrons tightly bound in rings!)
  const rubberGroup = new THREE.Group();
  rubberGroup.position.set(0, -1.05, 0);
  group.add(rubberGroup);

  const rShell = new THREE.Mesh(
    new THREE.CylinderGeometry(0.95, 0.95, 6.2, 36, 1, true, Math.PI * 0.48, Math.PI * 1.04),
    MATERIALS.rubberOuter
  );
  rShell.rotation.z = Math.PI / 2;
  rubberGroup.add(rShell);

  const rAtomMat = new THREE.MeshStandardMaterial({ color: 0x64748b, roughness: 0.55, metalness: 0.2 });
  const lockRingMat = new THREE.MeshBasicMaterial({ color: 0xfb7185, transparent: true, opacity: 0.55 });
  const boundEs = [];
  for (let i = 0; i < 5; i++) {
    for (let r = 0; r < 2; r++) {
      const ax = lerp(-2.2, 2.2, i / 4);
      const ay = (r - 0.5) * 0.78;
      const atom = new THREE.Mesh(cAtomGeo, rAtomMat);
      atom.position.set(ax, ay, -0.1);
      rubberGroup.add(atom);

      // Tight red orbital lock ring around each insulator atom
      const ring = new THREE.Mesh(new THREE.TorusGeometry(0.32, 0.02, 8, 28), lockRingMat);
      ring.position.set(ax, ay, 0.05);
      rubberGroup.add(ring);

      const e = createElectronMesh(0.75);
      rubberGroup.add(e);
      boundEs.push({ mesh: e, ax, ay, phase: i * 1.4 + r * 2.5 });
    }
  }

  return {
    group,
    update(t, localT, callouts) {
      group.rotation.y = lerp(-0.18, 0.18, easeInOutCubic(localT / 7.5));
      group.rotation.x = 0.10;

      // Copper: free electrons cruise smoothly left -> right
      for (const fe of freeEs) {
        const u = (fe.u0 + localT * 0.19) % 1.0;
        fe.mesh.position.set(lerp(-3.0, 3.0, u), fe.y + Math.sin(t * 4 + fe.phase) * 0.08, fe.z);
      }

      // Rubber: electrons stay locked tightly in tiny orbits around their home atom (ZERO net flow!)
      for (const be of boundEs) {
        const ang = t * 2.4 + be.phase;
        be.mesh.position.set(be.ax + Math.cos(ang) * 0.30, be.ay + Math.sin(ang) * 0.30, 0.14);
      }

      group.updateWorldMatrix(true, true);
      const op = smoothstep(0.6, 1.3, localT) * (1 - smoothstep(6.7, 7.2, localT));
      const topW = new THREE.Vector3(0, 0.9, 0.2).applyMatrix4(copperGroup.matrixWorld);
      const botW = new THREE.Vector3(0, -0.9, 0.2).applyMatrix4(rubberGroup.matrixWorld);
      callouts.push({ worldPos: topW, offsetX: 0, offsetY: -80, label: 'Copper · Conductor (Free Flow)', theme: 'cyan', opacity: op });
      callouts.push({ worldPos: botW, offsetX: 0, offsetY: 95, label: 'Rubber · Insulator (Locked Tight)', theme: 'coral', opacity: op });
    },
  };
}

// ===========================================================================
// SCENE 8: OPEN VS CLOSED CIRCUIT (3D Mechanical Toggle Switch)
// ===========================================================================
export function buildSwitchScene() {
  const group = new THREE.Group();
  group.visible = false;
  group.add(createStudioFloor(-2.25));

  const batt = createBattery({ voltageText: '1.5V', subLabel: 'BATTERY', scale: 0.95 });
  batt.group.position.set(-1.72, -0.35, 0);
  group.add(batt.group);

  const bulb = createLightBulb({ scale: 0.95, withPointLight: true });
  bulb.group.position.set(1.48, -0.55, 0);
  group.add(bulb.group);

  // Lower wire
  addWireSegment(group, [
    new THREE.Vector3(-1.72, -1.55, 0),
    new THREE.Vector3(-1.72, -2.02, 0),
    new THREE.Vector3(0.0, -2.04, 0),
    new THREE.Vector3(1.20, -1.96, 0),
    new THREE.Vector3(1.24, -1.48, 0),
  ]);

  // Upper wire LEFT of switch (Battery + to left switch contact at x = -0.55)
  addWireSegment(group, [
    new THREE.Vector3(-1.72, 0.98, 0),
    new THREE.Vector3(-1.72, 1.92, 0),
    new THREE.Vector3(-1.25, 2.02, 0),
    new THREE.Vector3(-0.58, 2.02, 0),
  ]);

  // Upper wire RIGHT of switch (right switch contact at x = +0.58 to bulb right)
  addWireSegment(group, [
    new THREE.Vector3(0.58, 2.02, 0),
    new THREE.Vector3(2.18, 2.00, 0),
    new THREE.Vector3(2.54, 1.52, 0),
    new THREE.Vector3(2.54, -1.05, 0),
    new THREE.Vector3(2.30, -1.48, 0),
    new THREE.Vector3(1.76, -1.48, 0),
  ]);

  // 3D Mechanical Brass Knife Switch mounted at top center (x = -0.58 to +0.58, y = 2.02)
  const postL = new THREE.Mesh(new THREE.CylinderGeometry(0.14, 0.16, 0.28, 20), MATERIALS.brass);
  postL.position.set(-0.58, 2.02, 0);
  group.add(postL);

  const postR = new THREE.Mesh(new THREE.CylinderGeometry(0.14, 0.16, 0.28, 20), MATERIALS.brass);
  postR.position.set(0.58, 2.02, 0);
  group.add(postR);

  // Pivoting switch blade anchored at left post (-0.58, 2.02, 0)
  const switchPivot = new THREE.Group();
  switchPivot.position.set(-0.58, 2.06, 0);
  group.add(switchPivot);

  const blade = new THREE.Mesh(new THREE.BoxGeometry(1.22, 0.11, 0.12), MATERIALS.brass);
  blade.position.x = 0.61;
  switchPivot.add(blade);

  const handle = new THREE.Mesh(
    new THREE.CylinderGeometry(0.11, 0.09, 0.42, 16),
    new THREE.MeshStandardMaterial({ color: 0xef4444, roughness: 0.35 })
  );
  handle.rotation.z = -Math.PI / 2;
  handle.position.set(1.22, 0.06, 0);
  switchPivot.add(handle);

  // Electron path
  const loopCurve = new THREE.CatmullRomCurve3([
    new THREE.Vector3(-1.72, -1.58, 0),
    new THREE.Vector3(-1.72, -2.02, 0),
    new THREE.Vector3(0.0, -2.04, 0),
    new THREE.Vector3(1.20, -1.96, 0),
    new THREE.Vector3(1.26, -0.35, 0),
    new THREE.Vector3(1.48, 0.56, 0),
    new THREE.Vector3(1.74, -0.35, 0),
    new THREE.Vector3(1.92, -1.42, 0),
    new THREE.Vector3(2.45, -1.25, 0),
    new THREE.Vector3(2.54, 1.50, 0),
    new THREE.Vector3(2.15, 2.00, 0),
    new THREE.Vector3(0.58, 2.02, 0),
    new THREE.Vector3(-0.58, 2.02, 0),
    new THREE.Vector3(-1.72, 1.88, 0),
    new THREE.Vector3(-1.72, 0.98, 0),
    new THREE.Vector3(-1.72, -0.35, 0),
  ], true, 'catmullrom', 0.22);

  const electrons = [];
  for (let i = 0; i < 32; i++) {
    const e = createElectronMesh(0.9);
    group.add(e);
    electrons.push({ mesh: e, u0: i / 32 });
  }

  return {
    group,
    update(t, localT, callouts) {
      group.position.set(-0.32, 0.68, 0);
      group.rotation.y = lerp(-0.14, 0.14, easeInOutCubic(localT / 7.5));
      group.rotation.x = 0.10;

      // Closed 0..2.4s -> flips OPEN 2.4..2.9s -> stays OPEN 2.9..5.3s -> closes 5.3..5.8s -> CLOSED 5.8..7.5s
      const openAmt = smoothstep(2.35, 2.85, localT) * (1 - smoothstep(5.35, 5.85, localT));
      const isClosed = 1 - openAmt;
      switchPivot.rotation.z = openAmt * 0.72; // lifts cleanly ~41 degrees!

      // Exact cumulative distance (flow stops cleanly while switch is open!)
      const seg1 = Math.min(localT, 2.55);
      const seg2 = Math.max(0, localT - 5.65);
      const dist = ((seg1 + seg2) * 0.125) % 1.0;

      batt.setPulse(isClosed, t);
      bulb.setHeat(isClosed * 0.98, t);

      for (const e of electrons) {
        const p = loopCurve.getPointAt((e.u0 + dist) % 1.0);
        const insideBatt = p.x < -1.45 && p.y > -1.42 && p.y < 0.92;
        const inOpenGap = openAmt > 0.2 && p.y > 1.8 && p.x > -0.52 && p.x < 0.52;
        e.mesh.visible = !insideBatt && !inOpenGap;
        e.mesh.position.copy(p);
      }

      group.updateWorldMatrix(true, true);
      const swWorld = new THREE.Vector3(0.05, 2.15, 0).applyMatrix4(group.matrixWorld);
      const op = smoothstep(0.4, 1.0, localT) * (1 - smoothstep(6.9, 7.3, localT));
      if (openAmt > 0.35) {
        callouts.push({ worldPos: swWorld, offsetX: 0, offsetY: -105, label: 'Switch Open → Gap Stops Flow!', theme: 'coral', opacity: op });
      } else {
        callouts.push({ worldPos: swWorld, offsetX: 0, offsetY: -105, label: 'Switch Closed → Complete Loop', theme: 'green', opacity: op });
      }
    },
  };
}

// ===========================================================================
// SCENE 9: SERIES CIRCUIT (2 Bulbs in One Loop — 1 Breaks -> Both Die)
// ===========================================================================
export function buildSeriesScene() {
  const group = new THREE.Group();
  group.visible = false;
  group.add(createStudioFloor(-2.35));

  const batt = createBattery({ voltageText: '3.0V', subLabel: 'SERIES', scale: 0.85 });
  batt.group.position.set(-1.95, -0.35, 0);
  group.add(batt.group);

  const bulb1 = createLightBulb({ scale: 0.74, withPointLight: true });
  bulb1.group.position.set(0.32, 0.42, 0);
  group.add(bulb1.group);

  const bulb2 = createLightBulb({ scale: 0.74, withPointLight: true });
  bulb2.group.position.set(2.05, -0.78, 0);
  group.add(bulb2.group);

  // Wire: Battery (-) -> Bulb 2 left -> Bulb 2 right -> Bulb 1 right -> Bulb 1 left -> Battery (+)
  addWireSegment(group, [
    new THREE.Vector3(-1.95, -1.42, 0),
    new THREE.Vector3(-1.95, -2.02, 0),
    new THREE.Vector3(0.0, -2.04, 0),
    new THREE.Vector3(1.75, -1.98, 0),
    new THREE.Vector3(1.85, -1.55, 0),
  ], 0.11, 56);

  addWireSegment(group, [
    new THREE.Vector3(2.26, -1.55, 0),
    new THREE.Vector3(2.58, -1.30, 0),
    new THREE.Vector3(2.58, -0.32, 0),
    new THREE.Vector3(0.75, -0.35, 0),
    new THREE.Vector3(0.54, -0.35, 0),
  ], 0.11, 48);

  addWireSegment(group, [
    new THREE.Vector3(0.10, -0.35, 0),
    new THREE.Vector3(-0.35, -0.35, 0),
    new THREE.Vector3(-0.65, 1.85, 0),
    new THREE.Vector3(-1.65, 1.92, 0),
    new THREE.Vector3(-1.95, 1.65, 0),
    new THREE.Vector3(-1.95, 0.82, 0),
  ], 0.11, 48);

  const loopCurve = new THREE.CatmullRomCurve3([
    new THREE.Vector3(-1.95, -1.42, 0),
    new THREE.Vector3(-1.95, -2.02, 0),
    new THREE.Vector3(0.0, -2.04, 0),
    new THREE.Vector3(1.80, -1.96, 0),
    new THREE.Vector3(1.86, -0.75, 0),
    new THREE.Vector3(2.05, 0.02, 0),
    new THREE.Vector3(2.24, -0.75, 0),
    new THREE.Vector3(2.55, -1.25, 0),
    new THREE.Vector3(2.55, -0.35, 0),
    new THREE.Vector3(0.55, -0.35, 0),
    new THREE.Vector3(0.52, 0.50, 0),
    new THREE.Vector3(0.32, 1.22, 0),
    new THREE.Vector3(0.12, 0.50, 0),
    new THREE.Vector3(0.08, -0.35, 0),
    new THREE.Vector3(-0.42, -0.25, 0),
    new THREE.Vector3(-0.65, 1.85, 0),
    new THREE.Vector3(-1.85, 1.88, 0),
    new THREE.Vector3(-1.95, 0.82, 0),
    new THREE.Vector3(-1.95, -0.35, 0),
  ], true, 'catmullrom', 0.2);

  const electrons = [];
  for (let i = 0; i < 32; i++) {
    const e = createElectronMesh(0.84);
    group.add(e);
    electrons.push({ mesh: e, u0: i / 32 });
  }

  return {
    group,
    update(t, localT, callouts) {
      group.position.set(-0.22, 0.65, 0);
      group.rotation.y = lerp(-0.14, 0.14, easeInOutCubic(localT / 7.5));
      group.rotation.x = 0.10;

      // Bulb 1 breaks at localT = 3.6s!
      const broken = localT >= 3.6;
      const alive = broken ? 0 : 1;
      const breakFlash = broken ? Math.max(0, 1 - (localT - 3.6) / 0.65) : 0;

      const dist = (Math.min(localT, 3.6) * 0.115) % 1.0;
      batt.setPulse(alive, t);
      bulb1.setHeat(alive * 0.68, t, broken);
      bulb1.setBreakFlash(breakFlash);
      bulb2.setHeat(alive * 0.68, t, false);

      for (const e of electrons) {
        const p = loopCurve.getPointAt((e.u0 + dist) % 1.0);
        const inside = p.x < -1.65 && p.y > -1.32 && p.y < 0.78;
        e.mesh.visible = !inside;
        e.mesh.position.copy(p);
      }

      group.updateWorldMatrix(true, true);
      const b1W = new THREE.Vector3(0, 1.35, 0).applyMatrix4(bulb1.group.matrixWorld);
      const b2W = new THREE.Vector3(0, 1.35, 0).applyMatrix4(bulb2.group.matrixWorld);
      const op = smoothstep(0.5, 1.1, localT) * (1 - smoothstep(6.8, 7.2, localT));

      if (!broken) {
        callouts.push({ worldPos: b1W, offsetX: -15, offsetY: -105, label: 'Shared Single Path', theme: 'cyan', opacity: op });
      } else {
        callouts.push({ worldPos: b1W, offsetX: -25, offsetY: -105, label: 'Bulb 1 Breaks!', theme: 'coral', opacity: op });
        callouts.push({ worldPos: b2W, offsetX: -120, offsetY: 165, label: 'Bulb 2 Goes Out Too', theme: 'coral', opacity: op });
      }
    },
  };
}

// ===========================================================================
// SCENE 10: PARALLEL CIRCUIT (2 Separate Branches — 1 Breaks, #2 Keeps Shining!)
// ===========================================================================
export function buildParallelScene() {
  const group = new THREE.Group();
  group.visible = false;
  group.add(createStudioFloor(-2.35));

  const batt = createBattery({ voltageText: '1.5V', subLabel: 'PARALLEL', scale: 0.85 });
  batt.group.position.set(-2.02, -0.25, 0);
  group.add(batt.group);

  const bulbTop = createLightBulb({ scale: 0.56, withPointLight: true });
  bulbTop.group.position.set(1.05, 1.02, 0);
  group.add(bulbTop.group);

  const bulbBot = createLightBulb({ scale: 0.56, withPointLight: true });
  bulbBot.group.position.set(1.05, -1.36, 0);
  group.add(bulbBot.group);

  // Left vertical feed rail from battery (-) up to both branch entries
  addWireSegment(group, [
    new THREE.Vector3(-2.02, -1.32, 0),
    new THREE.Vector3(-2.02, -2.02, 0),
    new THREE.Vector3(-0.32, -2.02, 0),
    new THREE.Vector3(-0.32, 0.25, 0),
  ], 0.11, 48);

  // Top branch: (-0.32, 0.25) -> BulbTop -> right rail (2.35, 0.25)
  addWireSegment(group, [
    new THREE.Vector3(-0.32, 0.25, 0),
    new THREE.Vector3(0.84, 0.25, 0),
  ], 0.10, 20);
  addWireSegment(group, [
    new THREE.Vector3(1.26, 0.25, 0),
    new THREE.Vector3(2.35, 0.25, 0),
  ], 0.10, 20);

  // Bottom branch: (-0.32, -1.88) -> BulbBot -> right rail (2.35, -1.88)
  addWireSegment(group, [
    new THREE.Vector3(-0.32, -1.88, 0),
    new THREE.Vector3(0.84, -1.88, 0),
  ], 0.10, 20);
  addWireSegment(group, [
    new THREE.Vector3(1.26, -1.88, 0),
    new THREE.Vector3(2.35, -1.88, 0),
  ], 0.10, 20);

  // Right return rail up & across to Battery (+)
  addWireSegment(group, [
    new THREE.Vector3(2.35, -1.88, 0),
    new THREE.Vector3(2.35, 2.15, 0),
    new THREE.Vector3(0.0, 2.22, 0),
    new THREE.Vector3(-2.02, 2.15, 0),
    new THREE.Vector3(-2.02, 0.92, 0),
  ], 0.11, 56);

  // Top branch electron loop
  const topLoop = new THREE.CatmullRomCurve3([
    new THREE.Vector3(-2.02, -1.35, 0),
    new THREE.Vector3(-2.02, -2.02, 0),
    new THREE.Vector3(-0.32, -2.02, 0),
    new THREE.Vector3(-0.32, 0.25, 0),
    new THREE.Vector3(0.85, 0.25, 0),
    new THREE.Vector3(1.05, 1.56, 0),
    new THREE.Vector3(1.25, 0.25, 0),
    new THREE.Vector3(2.35, 0.25, 0),
    new THREE.Vector3(2.35, 2.15, 0),
    new THREE.Vector3(-2.02, 2.15, 0),
    new THREE.Vector3(-2.02, 0.92, 0),
  ], true, 'catmullrom', 0.18);

  // Bottom branch electron loop
  const botLoop = new THREE.CatmullRomCurve3([
    new THREE.Vector3(-2.02, -1.35, 0),
    new THREE.Vector3(-2.02, -2.02, 0),
    new THREE.Vector3(-0.32, -1.94, 0),
    new THREE.Vector3(0.85, -1.88, 0),
    new THREE.Vector3(1.05, -0.58, 0),
    new THREE.Vector3(1.25, -1.88, 0),
    new THREE.Vector3(2.35, -1.88, 0),
    new THREE.Vector3(2.35, 2.15, 0),
    new THREE.Vector3(-2.02, 2.15, 0),
    new THREE.Vector3(-2.02, 0.92, 0),
  ], true, 'catmullrom', 0.18);

  const topEs = Array.from({ length: 16 }, (_, i) => {
    const e = createElectronMesh(0.78);
    group.add(e);
    return { mesh: e, u0: i / 16 };
  });
  const botEs = Array.from({ length: 18 }, (_, i) => {
    const e = createElectronMesh(0.82);
    group.add(e);
    return { mesh: e, u0: i / 18 };
  });

  return {
    group,
    update(t, localT, callouts) {
      group.position.set(-0.22, 0.58, 0);
      group.rotation.y = lerp(-0.14, 0.14, easeInOutCubic(localT / 7.5));
      group.rotation.x = 0.08;

      // Top bulb breaks at localT = 3.5s -> bottom bulb keeps shining at 100%!
      const topBroken = localT >= 3.5;
      const breakFlash = topBroken ? Math.max(0, 1 - (localT - 3.5) / 0.65) : 0;

      const distTop = (Math.min(localT, 3.5) * 0.125) % 1.0;
      const distBot = (localT * 0.13) % 1.0;

      batt.setPulse(1.0, t);
      bulbTop.setHeat(topBroken ? 0 : 1.0, t, topBroken);
      bulbTop.setBreakFlash(breakFlash);
      bulbBot.setHeat(1.05, t, false);

      for (const e of topEs) {
        const p = topLoop.getPointAt((e.u0 + distTop) % 1.0);
        const inside = p.x < -1.70 && p.y > -1.25 && p.y < 0.85;
        // Hide stopped top-loop electrons on shared rails after break so bottom flow looks ultra-clean
        const onBranch1Only = p.x > -0.25 && p.x < 2.25 && p.y > -0.2;
        e.mesh.visible = !inside && (!topBroken || onBranch1Only);
        e.mesh.position.copy(p);
      }

      for (const e of botEs) {
        const p = botLoop.getPointAt((e.u0 + distBot) % 1.0);
        const inside = p.x < -1.70 && p.y > -1.25 && p.y < 0.85;
        e.mesh.visible = !inside;
        e.mesh.position.copy(p);
      }

      group.updateWorldMatrix(true, true);
      const tW = new THREE.Vector3(0, 1.35, 0).applyMatrix4(bulbTop.group.matrixWorld);
      const bW = new THREE.Vector3(0, 0.5, 0).applyMatrix4(bulbBot.group.matrixWorld);
      const op = smoothstep(0.5, 1.1, localT) * (1 - smoothstep(6.8, 7.2, localT));

      if (!topBroken) {
        callouts.push({ worldPos: tW, offsetX: -10, offsetY: -95, label: '2 Independent Lanes', theme: 'cyan', opacity: op });
      } else {
        callouts.push({ worldPos: tW, offsetX: -15, offsetY: -95, label: 'Lane 1 Breaks', theme: 'coral', opacity: op });
        callouts.push({ worldPos: bW, offsetX: -20, offsetY: 165, label: 'Lane 2 Keeps Shining!', theme: 'green', opacity: op });
      }
    },
  };
}

// ===========================================================================
// SCENE 11: SHORT CIRCUIT (Zero-Resistance Bypass Overheats!)
// ===========================================================================
export function buildShortCircuitScene() {
  const group = new THREE.Group();
  group.visible = false;
  group.add(createStudioFloor(-2.25));

  const batt = createBattery({ voltageText: '1.5V', subLabel: 'BATTERY', scale: 0.92 });
  batt.group.position.set(-1.75, -0.35, 0);
  group.add(batt.group);

  const bulb = createLightBulb({ scale: 0.92, withPointLight: true });
  bulb.group.position.set(1.55, -0.55, 0);
  group.add(bulb.group);

  // Normal circuit wires
  addWireSegment(group, [
    new THREE.Vector3(-1.75, -1.52, 0),
    new THREE.Vector3(-1.75, -2.02, 0),
    new THREE.Vector3(1.26, -2.02, 0),
    new THREE.Vector3(1.30, -1.48, 0),
  ]);
  addWireSegment(group, [
    new THREE.Vector3(1.80, -1.48, 0),
    new THREE.Vector3(2.45, -1.30, 0),
    new THREE.Vector3(2.48, 1.65, 0),
    new THREE.Vector3(2.10, 2.00, 0),
    new THREE.Vector3(-1.75, 2.00, 0),
    new THREE.Vector3(-1.75, 0.98, 0),
  ]);

  // Bare copper SHORTCUT wire that drops directly vertically at x = -0.22 between top & bottom wires!
  const shortWireMat = new THREE.MeshStandardMaterial({
    color: 0xd97745,
    emissive: 0xff2200,
    emissiveIntensity: 0.0,
    metalness: 0.85,
    roughness: 0.25,
  });
  const shortWire = new THREE.Mesh(new THREE.CylinderGeometry(0.11, 0.11, 4.02, 20), shortWireMat);
  shortWire.position.set(-0.22, -0.01, 0.02);
  group.add(shortWire);

  // Red-hot danger glow along shortcut wire
  const dangerGlowMat = new THREE.SpriteMaterial({
    map: GLOW_TEX.redHot,
    transparent: true,
    blending: THREE.AdditiveBlending,
    depthWrite: false,
    opacity: 0,
  });
  const dangerGlow = new THREE.Sprite(dangerGlowMat);
  dangerGlow.position.set(-0.22, 0.0, 0.15);
  dangerGlow.scale.set(2.2, 4.6, 1);
  group.add(dangerGlow);

  // Sparks popping off overheating shortcut wire
  const sparks = Array.from({ length: 10 }, (_, i) => {
    const spMat = new THREE.SpriteMaterial({
      map: GLOW_TEX.redHot,
      transparent: true,
      blending: THREE.AdditiveBlending,
      depthWrite: false,
      opacity: 0,
    });
    const sp = new THREE.Sprite(spMat);
    sp.scale.setScalar(0.32);
    group.add(sp);
    return { sprite: sp, mat: spMat, y0: lerp(-1.5, 1.5, i / 9), phase: i * 2.1, dir: i % 2 === 0 ? 1 : -1 };
  });

  // Normal loop vs Short-circuit loop
  const normalLoop = new THREE.CatmullRomCurve3([
    new THREE.Vector3(-1.75, -1.52, 0),
    new THREE.Vector3(-1.75, -2.02, 0),
    new THREE.Vector3(1.26, -2.02, 0),
    new THREE.Vector3(1.32, -0.35, 0),
    new THREE.Vector3(1.55, 0.52, 0),
    new THREE.Vector3(1.80, -0.35, 0),
    new THREE.Vector3(2.45, -1.30, 0),
    new THREE.Vector3(2.48, 1.65, 0),
    new THREE.Vector3(-1.75, 2.00, 0),
    new THREE.Vector3(-1.75, 0.98, 0),
  ], true, 'catmullrom', 0.2);

  const shortLoop = new THREE.CatmullRomCurve3([
    new THREE.Vector3(-1.75, -1.52, 0),
    new THREE.Vector3(-1.75, -2.02, 0),
    new THREE.Vector3(-0.22, -2.02, 0),
    new THREE.Vector3(-0.22, 0.0, 0),
    new THREE.Vector3(-0.22, 2.00, 0),
    new THREE.Vector3(-1.75, 2.00, 0),
    new THREE.Vector3(-1.75, 0.98, 0),
  ], true, 'catmullrom', 0.15);

  const electrons = Array.from({ length: 28 }, (_, i) => {
    const e = createElectronMesh(0.88);
    group.add(e);
    return { mesh: e, u0: i / 28 };
  });

  return {
    group,
    update(t, localT, callouts) {
      group.position.set(-0.25, 0.65, 0);
      group.rotation.y = lerp(-0.14, 0.14, easeInOutCubic(localT / 7.5));
      group.rotation.x = 0.10;

      // Shortcut wire drops cleanly into place between 1.9s and 2.5s!
      const drop = easeOutCubic(clamp((localT - 1.8) / 0.65, 0, 1));
      shortWire.visible = localT > 1.75;
      shortWire.position.z = lerp(3.5, 0.02, drop);

      const isShort = localT >= 2.45;
      const heat = smoothstep(2.45, 4.2, localT);
      const pulse = 0.8 + 0.2 * Math.sin(t * 14.0);

      shortWireMat.emissiveIntensity = heat * 4.5 * pulse;
      dangerGlowMat.opacity = heat * 0.68 * pulse;
      bulb.setHeat(isShort ? Math.max(0, 1 - (localT - 2.45) * 2.5) : 0.95, t);
      batt.setPulse(1.0, t * (isShort ? 2.5 : 1.0));

      const curve = isShort ? shortLoop : normalLoop;
      const speed = isShort ? 0.52 : 0.12;
      const dist = (localT * speed) % 1.0;

      for (const e of electrons) {
        const p = curve.getPointAt((e.u0 + dist) % 1.0);
        const inside = p.x < -1.45 && p.y > -1.38 && p.y < 0.88;
        e.mesh.visible = !inside;
        e.mesh.position.copy(p);
      }

      for (const sp of sparks) {
        const cycle = (t * 2.2 + sp.phase) % 1.0;
        sp.sprite.position.set(
          -0.22 + sp.dir * cycle * 0.75,
          sp.y0 + Math.sin(cycle * Math.PI) * 0.35,
          0.2
        );
        sp.mat.opacity = heat * (1 - cycle) * 0.9;
      }

      group.updateWorldMatrix(true, true);
      const swW = new THREE.Vector3(-0.22, 0.2, 0.1).applyMatrix4(group.matrixWorld);
      const op = smoothstep(2.6, 3.2, localT) * (1 - smoothstep(6.8, 7.2, localT));
      if (isShort) {
        callouts.push({ worldPos: swW, offsetX: 195, offsetY: -130, label: 'Shortcut → Wire Overheats!', theme: 'coral', opacity: op });
      }
    },
  };
}

// ===========================================================================
// SCENE 12 & 13: DC (Steady Flow) vs AC (Oscillating Sine Wave)
// ===========================================================================
export function buildDcAcScene() {
  const group = new THREE.Group();
  group.visible = false;
  group.add(createStudioFloor(-2.25));

  // Left source swaps cleanly between DC Battery (Beat 12) and AC Power Outlet Box (Beat 13)
  const dcBatt = createBattery({ voltageText: 'DC', subLabel: 'DIRECT', scale: 0.92 });
  dcBatt.group.position.set(-1.78, -0.35, 0);
  group.add(dcBatt.group);

  // Stylized 3D AC Source Block with glowing '~' face
  const acBoxGroup = new THREE.Group();
  acBoxGroup.position.set(-1.78, -0.35, 0);
  group.add(acBoxGroup);

  const acCanvas = document.createElement('canvas');
  acCanvas.width = 512;
  acCanvas.height = 512;
  const ctx = acCanvas.getContext('2d');
  ctx.fillStyle = '#0f172a';
  ctx.fillRect(0, 0, 512, 512);
  ctx.strokeStyle = '#38bdf8';
  ctx.lineWidth = 14;
  ctx.strokeRect(24, 24, 464, 464);
  ctx.fillStyle = '#38bdf8';
  ctx.font = '900 180px Inter, sans-serif';
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('~', 256, 215);
  ctx.fillStyle = '#f8fafc';
  ctx.font = '800 54px Inter, sans-serif';
  ctx.fillText('AC OUTLET', 256, 375);
  const acTex = new THREE.CanvasTexture(acCanvas);
  acTex.colorSpace = THREE.SRGBColorSpace;

  const acBody = new THREE.Mesh(
    new THREE.BoxGeometry(1.38, 2.25, 1.15),
    new THREE.MeshStandardMaterial({ map: acTex, roughness: 0.35, metalness: 0.3 })
  );
  acBoxGroup.add(acBody);

  const bulb = createLightBulb({ scale: 0.92, withPointLight: true });
  bulb.group.position.set(1.52, -0.55, 0);
  group.add(bulb.group);

  addWireSegment(group, [
    new THREE.Vector3(-1.78, -1.52, 0),
    new THREE.Vector3(-1.78, -2.02, 0),
    new THREE.Vector3(1.24, -2.02, 0),
    new THREE.Vector3(1.28, -1.48, 0),
  ]);
  addWireSegment(group, [
    new THREE.Vector3(1.78, -1.48, 0),
    new THREE.Vector3(2.45, -1.30, 0),
    new THREE.Vector3(2.48, 1.55, 0),
    new THREE.Vector3(2.08, 1.92, 0),
    new THREE.Vector3(-1.78, 1.92, 0),
    new THREE.Vector3(-1.78, 0.96, 0),
  ]);

  const loopCurve = new THREE.CatmullRomCurve3([
    new THREE.Vector3(-1.78, -1.52, 0),
    new THREE.Vector3(-1.78, -2.02, 0),
    new THREE.Vector3(1.24, -2.02, 0),
    new THREE.Vector3(1.30, -0.35, 0),
    new THREE.Vector3(1.52, 0.54, 0),
    new THREE.Vector3(1.78, -0.35, 0),
    new THREE.Vector3(2.45, -1.30, 0),
    new THREE.Vector3(2.48, 1.55, 0),
    new THREE.Vector3(-1.78, 1.92, 0),
    new THREE.Vector3(-1.78, 0.96, 0),
  ], true, 'catmullrom', 0.2);

  const electrons = Array.from({ length: 30 }, (_, i) => {
    const e = createElectronMesh(0.88);
    group.add(e);
    return { mesh: e, u0: i / 30 };
  });

  // Floating 3D Waveform Ribbon above the circuit (thick luminous beads + line!)
  const WAVE_PTS = 48;
  const wavePositions = new Float32Array(WAVE_PTS * 3);
  const waveGeo = new THREE.BufferGeometry();
  waveGeo.setAttribute('position', new THREE.BufferAttribute(wavePositions, 3));
  const waveMat = new THREE.LineBasicMaterial({ color: 0x38bdf8 });
  const waveLine = new THREE.Line(waveGeo, waveMat);
  waveLine.position.set(0.25, 2.72, 0.1);
  group.add(waveLine);

  const waveBeadGeo = new THREE.SphereGeometry(0.052, 10, 10);
  const waveBeadMat = new THREE.MeshBasicMaterial({ color: 0x38bdf8 });
  const waveBeads = Array.from({ length: WAVE_PTS }, () => {
    const m = new THREE.Mesh(waveBeadGeo, waveBeadMat);
    m.position.set(0, 2.72, 0.1);
    group.add(m);
    return m;
  });

  // Subtle horizontal zero-axis behind the waveform
  const axisLine = new THREE.Mesh(
    new THREE.BoxGeometry(4.4, 0.025, 0.02),
    new THREE.MeshBasicMaterial({ color: 0x475569, transparent: true, opacity: 0.75 })
  );
  axisLine.position.set(0.25, 2.72, 0.08);
  group.add(axisLine);

  return {
    group,
    update(t, localT, isAC, callouts) {
      group.position.set(-0.24, 0.42, 0);
      group.rotation.y = lerp(-0.14, 0.14, easeInOutCubic(localT / 7.5));
      group.rotation.x = 0.09;

      dcBatt.group.visible = !isAC;
      acBoxGroup.visible = isAC;
      dcBatt.setPulse(!isAC ? 1 : 0, t);
      bulb.setHeat(0.95, t);

      // Update floating 3D waveform line + thick luminous beads!
      const posAttr = waveGeo.attributes.position;
      const colHex = isAC ? 0x38bdf8 : 0xfbbf24;
      waveMat.color.setHex(colHex);
      waveBeadMat.color.setHex(colHex);
      for (let i = 0; i < WAVE_PTS; i++) {
        const u = i / (WAVE_PTS - 1);
        const x = lerp(-2.1, 2.1, u);
        const y = isAC ? Math.sin(u * Math.PI * 4 - t * 4.5) * 0.48 : 0.36;
        posAttr.setXYZ(i, x, y, 0);
        waveBeads[i].position.set(0.25 + x, 2.72 + y, 0.1);
      }
      posAttr.needsUpdate = true;

      // Electrons: steady unidirectional march in DC vs crisp back-and-forth oscillation in AC!
      for (const e of electrons) {
        const shift = isAC ? Math.sin(t * 3.8) * 0.036 : (localT * 0.125) % 1.0;
        const u = ((e.u0 + shift) % 1.0 + 1.0) % 1.0;
        const p = loopCurve.getPointAt(u);
        const inside = p.x < -1.15 && p.y > -1.40 && p.y < 0.85;
        e.mesh.visible = !inside;
        e.mesh.position.copy(p);
      }

      group.updateWorldMatrix(true, true);
      const wTop = new THREE.Vector3(0.25, 3.15, 0.1).applyMatrix4(group.matrixWorld);
      const wWire = new THREE.Vector3(-0.2, -2.02, 0).applyMatrix4(group.matrixWorld);
      const op = smoothstep(0.5, 1.1, localT) * (1 - smoothstep(6.8, 7.2, localT));

      if (!isAC) {
        callouts.push({ worldPos: wTop, offsetX: 15, offsetY: -62, label: 'DC · Flat Steady Push', theme: 'gold', opacity: op });
        callouts.push({ worldPos: wWire, offsetX: 10, offsetY: -105, label: 'One Constant Direction →', theme: 'cyan', opacity: op });
      } else {
        callouts.push({ worldPos: wTop, offsetX: 15, offsetY: -62, label: 'AC · Alternating Sine Wave', theme: 'cyan', opacity: op });
        callouts.push({ worldPos: wWire, offsetX: 10, offsetY: -105, label: '⇄ Back & Forth 50–60× / sec', theme: 'cyan', opacity: op });
      }
    },
  };
}

// ===========================================================================
// SCENE 14: 3D GENERATOR (Spinning N/S Bar Magnet inside Copper Coil)
// ===========================================================================
export function buildGeneratorScene() {
  const group = new THREE.Group();
  group.visible = false;

  // Helical 3D Copper Coil wrapping around the spinning magnet
  const coilPts = [];
  const turns = 7;
  for (let i = 0; i <= 180; i++) {
    const u = i / 180;
    const x = lerp(-1.85, 1.85, u);
    const ang = u * turns * Math.PI * 2;
    coilPts.push(new THREE.Vector3(x, Math.cos(ang) * 1.48, Math.sin(ang) * 1.48));
  }
  const coilCurve = new THREE.CatmullRomCurve3(coilPts);
  const coilMesh = new THREE.Mesh(
    new THREE.TubeGeometry(coilCurve, 180, 0.13, 14, false),
    MATERIALS.copperOuter
  );
  group.add(coilMesh);

  // Subtle magnetic field rings around the magnet
  const fieldRings = [];
  for (let i = 0; i < 3; i++) {
    const mat = new THREE.MeshBasicMaterial({ color: 0x38bdf8, transparent: true, opacity: 0.25 });
    const ring = new THREE.Mesh(new THREE.TorusGeometry(1.15 + i * 0.35, 0.018, 10, 48), mat);
    group.add(ring);
    fieldRings.push({ ring, mat });
  }

  // Spinning 3D Bar Magnet (Red North + Blue South)
  const magnetGroup = new THREE.Group();
  group.add(magnetGroup);

  const northMat = new THREE.MeshStandardMaterial({ color: 0xef4444, emissive: 0x991b1b, emissiveIntensity: 0.45, roughness: 0.3, metalness: 0.4 });
  const southMat = new THREE.MeshStandardMaterial({ color: 0x3b82f6, emissive: 0x1d4ed8, emissiveIntensity: 0.45, roughness: 0.3, metalness: 0.4 });

  const northHalf = new THREE.Mesh(new THREE.BoxGeometry(1.05, 0.56, 0.56), northMat);
  northHalf.position.x = 0.525;
  magnetGroup.add(northHalf);

  const southHalf = new THREE.Mesh(new THREE.BoxGeometry(1.05, 0.56, 0.56), southMat);
  southHalf.position.x = -0.525;
  magnetGroup.add(southHalf);

  // Metallic center shaft
  const shaft = new THREE.Mesh(new THREE.CylinderGeometry(0.09, 0.09, 1.6, 16), MATERIALS.metalTerminal);
  shaft.rotation.x = Math.PI / 2;
  magnetGroup.add(shaft);

  // Glowing electrons pushed along the copper coil as the magnet spins!
  const coilElectrons = Array.from({ length: 24 }, (_, i) => {
    const e = createElectronMesh(0.86);
    group.add(e);
    return { mesh: e, u0: i / 24 };
  });

  // Small indicator light bulb mounted below-right powered by the generator!
  const bulb = createLightBulb({ scale: 0.58, withPointLight: true });
  bulb.group.position.set(1.75, -2.15, 0);
  group.add(bulb.group);

  addWireSegment(group, [
    new THREE.Vector3(-1.85, 1.48, 0),
    new THREE.Vector3(-2.35, 1.48, 0),
    new THREE.Vector3(-2.35, -2.55, 0),
    new THREE.Vector3(1.58, -2.55, 0),
  ], 0.09, 44);
  addWireSegment(group, [
    new THREE.Vector3(1.85, 1.48, 0),
    new THREE.Vector3(2.35, 1.48, 0),
    new THREE.Vector3(2.35, -2.55, 0),
    new THREE.Vector3(1.92, -2.55, 0),
  ], 0.09, 44);

  return {
    group,
    update(t, localT, callouts) {
      group.position.set(0, 0.72, 0);
      group.rotation.y = lerp(-0.28, 0.24, easeInOutCubic(localT / 7.5));
      group.rotation.x = 0.16;

      // Magnet spins smoothly around Z axis, generating alternating current!
      const spinAngle = localT * 2.6;
      magnetGroup.rotation.z = spinAngle;

      fieldRings.forEach((fr, idx) => {
        fr.ring.rotation.z = spinAngle + idx * 0.5;
        fr.ring.rotation.y = Math.PI / 2 + Math.sin(spinAngle) * 0.4;
        fr.mat.opacity = 0.18 + 0.22 * Math.abs(Math.sin(spinAngle + idx));
      });

      const osc = Math.sin(spinAngle) * 0.032;
      for (const e of coilElectrons) {
        const u = ((e.u0 + osc) % 1.0 + 1.0) % 1.0;
        e.mesh.position.copy(coilCurve.getPointAt(u));
      }

      bulb.setHeat(0.78 + 0.28 * Math.abs(Math.sin(spinAngle)), t);

      group.updateWorldMatrix(true, true);
      const magW = new THREE.Vector3(0, 0.2, 0.3).applyMatrix4(group.matrixWorld);
      const coilW = new THREE.Vector3(-1.2, 1.45, 0.3).applyMatrix4(group.matrixWorld);
      const op = smoothstep(0.5, 1.1, localT) * (1 - smoothstep(6.8, 7.2, localT));

      callouts.push({ worldPos: coilW, offsetX: -45, offsetY: -135, label: 'Copper Coil', theme: 'cyan', opacity: op });
      callouts.push({ worldPos: magW, offsetX: -145, offsetY: 225, label: 'Spinning Magnet (N / S)', theme: 'coral', opacity: op });
    },
  };
}

// ===========================================================================
// SCENE 15: POWER PLANT TO YOUR HOME (Stylized 3D Grid Diorama)
// ===========================================================================
export function buildPowerGridScene() {
  const group = new THREE.Group();
  group.visible = false;
  group.add(createStudioFloor(-1.55));

  // Base platform strip
  const groundPad = new THREE.Mesh(
    new THREE.BoxGeometry(7.2, 0.22, 2.2),
    new THREE.MeshStandardMaterial({ color: 0x0f172a, roughness: 0.65, metalness: 0.2 })
  );
  groundPad.position.set(0, -1.44, 0);
  group.add(groundPad);

  // 1) Left: 3D Wind Turbine (-2.65)
  const turbineGroup = new THREE.Group();
  turbineGroup.position.set(-2.65, -1.32, 0);
  group.add(turbineGroup);

  const whiteMat = new THREE.MeshStandardMaterial({ color: 0xe2e8f0, roughness: 0.3, metalness: 0.2 });
  const mast = new THREE.Mesh(new THREE.CylinderGeometry(0.08, 0.14, 2.65, 16), whiteMat);
  mast.position.y = 1.32;
  turbineGroup.add(mast);

  const nacelle = new THREE.Mesh(new THREE.BoxGeometry(0.32, 0.24, 0.42), whiteMat);
  nacelle.position.set(0, 2.66, 0.05);
  turbineGroup.add(nacelle);

  const rotorPivot = new THREE.Group();
  rotorPivot.position.set(0, 2.66, 0.28);
  turbineGroup.add(rotorPivot);

  const hub = new THREE.Mesh(new THREE.SphereGeometry(0.11, 14, 14), MATERIALS.metalTerminal);
  rotorPivot.add(hub);
  for (let i = 0; i < 3; i++) {
    const bladeHolder = new THREE.Group();
    bladeHolder.rotation.z = (i * Math.PI * 2) / 3;
    const blade = new THREE.Mesh(new THREE.BoxGeometry(0.11, 1.15, 0.03), whiteMat);
    blade.position.y = 0.60;
    bladeHolder.add(blade);
    rotorPivot.add(bladeHolder);
  }

  // 2) Center-Left: 3D High-Voltage Transmission Pylon Tower (-0.65)
  const pylonGroup = new THREE.Group();
  pylonGroup.position.set(-0.65, -1.32, 0);
  group.add(pylonGroup);

  const steelMat = new THREE.MeshStandardMaterial({ color: 0x64748b, metalness: 0.78, roughness: 0.35 });
  const pylonBody = new THREE.Mesh(new THREE.CylinderGeometry(0.12, 0.42, 2.55, 4), steelMat);
  pylonBody.position.y = 1.28;
  pylonBody.rotation.y = Math.PI / 4;
  pylonGroup.add(pylonBody);

  const arm1 = new THREE.Mesh(new THREE.BoxGeometry(1.15, 0.08, 0.10), steelMat);
  arm1.position.y = 2.15;
  pylonGroup.add(arm1);
  const arm2 = new THREE.Mesh(new THREE.BoxGeometry(0.85, 0.08, 0.10), steelMat);
  arm2.position.y = 1.65;
  pylonGroup.add(arm2);

  // 3) Center-Right: Step-Down Transformer Substation (+0.95)
  const transGroup = new THREE.Group();
  transGroup.position.set(0.95, -1.32, 0);
  group.add(transGroup);

  const transBox = new THREE.Mesh(
    new THREE.BoxGeometry(0.88, 0.92, 0.78),
    new THREE.MeshStandardMaterial({ color: 0x334155, roughness: 0.4, metalness: 0.55 })
  );
  transBox.position.y = 0.46;
  transGroup.add(transBox);

  // Ceramic insulator bushings on top of transformer
  for (const dx of [-0.22, 0.22]) {
    const bush = new THREE.Mesh(new THREE.CylinderGeometry(0.07, 0.09, 0.36, 12), MATERIALS.copperOuter);
    bush.position.set(dx, 1.08, 0);
    transGroup.add(bush);
  }

  // 4) Right: Stylized 3D House (+2.55) with glowing warm windows!
  const houseGroup = new THREE.Group();
  houseGroup.position.set(2.55, -1.32, 0);
  group.add(houseGroup);

  const houseWalls = new THREE.Mesh(
    new THREE.BoxGeometry(1.28, 1.05, 1.15),
    new THREE.MeshStandardMaterial({ color: 0x1e293b, roughness: 0.6 })
  );
  houseWalls.position.y = 0.52;
  houseGroup.add(houseWalls);

  const roof = new THREE.Mesh(
    new THREE.ConeGeometry(1.06, 0.68, 4),
    new THREE.MeshStandardMaterial({ color: 0x475569, roughness: 0.55 })
  );
  roof.position.y = 1.38;
  roof.rotation.y = Math.PI / 4;
  houseGroup.add(roof);

  const winMat = new THREE.MeshStandardMaterial({
    color: 0x334155,
    emissive: 0xffb703,
    emissiveIntensity: 0.0,
    roughness: 0.2,
  });
  const winL = new THREE.Mesh(new THREE.PlaneGeometry(0.32, 0.34), winMat);
  winL.position.set(-0.28, 0.58, 0.585);
  houseGroup.add(winL);

  const winR = new THREE.Mesh(new THREE.PlaneGeometry(0.32, 0.34), winMat);
  winR.position.set(0.28, 0.58, 0.585);
  houseGroup.add(winR);

  const houseGlowMat = new THREE.SpriteMaterial({
    map: GLOW_TEX.warm,
    transparent: true,
    blending: THREE.AdditiveBlending,
    depthWrite: false,
    opacity: 0,
  });
  const houseGlow = new THREE.Sprite(houseGlowMat);
  houseGlow.position.set(0, 0.6, 0.85);
  houseGlow.scale.setScalar(2.4);
  houseGroup.add(houseGlow);

  // Power lines linking Turbine -> Pylon -> Transformer -> House
  const gridCurve = new THREE.CatmullRomCurve3([
    new THREE.Vector3(-2.65, -0.7, 0),
    new THREE.Vector3(-1.75, 0.45, 0),
    new THREE.Vector3(-0.65, 0.82, 0),
    new THREE.Vector3(0.15, 0.32, 0),
    new THREE.Vector3(0.95, -0.10, 0),
    new THREE.Vector3(1.75, -0.42, 0),
    new THREE.Vector3(2.45, -0.58, 0),
  ]);
  const lineMesh = new THREE.Mesh(
    new THREE.TubeGeometry(gridCurve, 96, 0.045, 10, false),
    new THREE.MeshBasicMaterial({ color: 0x38bdf8, transparent: true, opacity: 0.55 })
  );
  group.add(lineMesh);

  // Luminous energy pulses travelling along the power grid into the home!
  const pulses = Array.from({ length: 14 }, (_, i) => {
    const e = createElectronMesh(0.85, i % 2 === 0 ? GLOW_TEX.warm : GLOW_TEX.cyan);
    group.add(e);
    return { mesh: e, u0: i / 14 };
  });

  return {
    group,
    update(t, localT, callouts) {
      group.position.set(0, 0.55, 0);
      group.rotation.y = lerp(-0.24, 0.22, easeInOutCubic(localT / 7.5));
      group.rotation.x = 0.18;

      rotorPivot.rotation.z = -localT * 2.2;

      for (const p of pulses) {
        const u = (p.u0 + localT * 0.22) % 1.0;
        p.mesh.position.copy(gridCurve.getPointAt(u));
      }

      const homeLit = smoothstep(0.9, 2.2, localT);
      winMat.color.setHex(homeLit > 0.2 ? 0xfff3c4 : 0x334155);
      winMat.emissiveIntensity = homeLit * 4.0;
      houseGlowMat.opacity = homeLit * 0.65;

      group.updateWorldMatrix(true, true);
      const op = smoothstep(0.5, 1.1, localT) * (1 - smoothstep(6.8, 7.2, localT));
      const pylW = new THREE.Vector3(0, 2.15, 0).applyMatrix4(pylonGroup.matrixWorld);
      const trW = new THREE.Vector3(0, 0.9, 0).applyMatrix4(transGroup.matrixWorld);
      const hmW = new THREE.Vector3(0, 1.4, 0).applyMatrix4(houseGroup.matrixWorld);

      callouts.push({ worldPos: pylW, offsetX: -35, offsetY: -125, label: 'High-Voltage Lines', theme: 'cyan', opacity: op });
      callouts.push({ worldPos: trW, offsetX: -40, offsetY: 165, label: 'Step-Down Transformer', theme: 'gold', opacity: op });
      callouts.push({ worldPos: hmW, offsetX: -35, offsetY: -115, label: 'Your Home', theme: 'gold', opacity: op });
    },
  };
}
