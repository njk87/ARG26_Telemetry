<script lang="ts">
    import { onMount } from 'svelte';
    import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';

    let canvas: HTMLCanvasElement;
    let loadingDone = $state(false);
    let selectedView = $state('FULL CAR');

    const VIEWS = ['FULL CAR', 'SUSPENSION', 'AERO', 'POWERTRAIN'];

    // Keyword patterns for each subsystem — matched against node + parent names
    const SUBSYSTEM_PATTERNS: Record<string, RegExp> = {
        'SUSPENSION': /suspension|arm|wishbone|upright|hub|pushrod|pullrod|spring|shock|damper|toe.?link|camber|knuckle|rocker|bell.?crank|a.?arm/i,
        'AERO':       /aero|wing|diffuser|floor|splitter|endplate|vane|gurney|flap|undertray|skirt/i,
        'ERGO':       /ergo|seat|steering|pedal|cockpit|harness|footrest|headrest|driver|halo|roll.?hoop/i,
        'POWERTRAIN': /motor|inverter|gearbox|axle|driveshaft|accumulator|battery|bms|hv|tractive|pack|halfshaft|differential/i,
    };

    // Parts to exclude from a subsystem view even if the name would otherwise match
    const SUBSYSTEM_EXCLUDE: Partial<Record<string, RegExp>> = {
        'SUSPENSION': /jack/i,
    };

    /* Car stats for the side panels */
    const carStats = {
        left: [
            { label: 'PEAK POWER',        value: '80 kW'    },
            { label: 'TORQUE / WHEEL',    value: '21 Nm'    },
            { label: 'TOP SPEED',         value: '~73 mph'  },
            { label: 'WEIGHT',            value: '~400 lbs' },
        ],
        right: [
            { label: '0 – 60',     value: '3.8 s'    },
            { label: 'WHEELBASE',  value: '1524 mm'  },
            { label: 'DOWNFORCE',  value: '445 N'    },
            { label: 'PACK VOLTS', value: '540 V'    },
        ],
    };

    // Wired up after the model loads; called when user clicks a view button
    let applyView: (view: string) => void = () => {};

    function selectView(view: string) {
        selectedView = view;
        applyView(view);
    }

    onMount(() => {
        let animId: number;
        let renderer: any;

        (async () => {
            const THREE = await import('three');
            const { OrbitControls } = await import(
                'three/examples/jsm/controls/OrbitControls.js' as any
            );

            /* ── Scene ────────────────────────────────────────── */
            const scene = new THREE.Scene();
            scene.background = new THREE.Color(0x060608);
            scene.fog = new THREE.Fog(0x060608, 18, 35);

            /* ── Camera ───────────────────────────────────────── */
            const w = canvas.clientWidth;
            const h = canvas.clientHeight;
            const camera = new THREE.PerspectiveCamera(45, w / h, 0.1, 100);
            camera.position.set(0, 2.5, 8);

            /* ── Renderer ─────────────────────────────────────── */
            renderer = new THREE.WebGLRenderer({ canvas, antialias: true });
            renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
            renderer.setSize(w, h, false);
            renderer.shadowMap.enabled = true;
            renderer.shadowMap.type = THREE.PCFSoftShadowMap;
            renderer.toneMapping = THREE.ACESFilmicToneMapping;
            renderer.toneMappingExposure = 1.4;

            /* ── Orbit controls ───────────────────────────────── */
            const controls = new OrbitControls(camera, renderer.domElement);
            controls.enableDamping = true;
            controls.dampingFactor = 0.06;
            controls.minDistance = 4;
            controls.maxDistance = 16;
            controls.maxPolarAngle = Math.PI / 2.05;
            controls.target.set(0, 0.6, 0);


            /* ── Lights ───────────────────────────────────────── */
            scene.add(new THREE.AmbientLight(0x2233aa, 1.8));

            const spot = new THREE.SpotLight(0xffffff, 18);
            spot.position.set(0, 14, 0);
            spot.target.position.set(0, 0.6, 0);
            spot.angle = Math.PI / 5.5;
            spot.penumbra = 0.35;
            spot.decay = 1.4;
            spot.distance = 28;
            spot.castShadow = true;
            spot.shadow.mapSize.set(4096, 4096);
            spot.shadow.camera.near = 2;
            spot.shadow.camera.far = 24;
            spot.shadow.bias = -0.001;
            scene.add(spot);
            scene.add(spot.target);

            const spot2 = new THREE.SpotLight(0xffffff, 6);
            spot2.position.set(-6, 10, 6);
            spot2.target.position.set(0, 0.5, 0);
            spot2.angle = Math.PI / 7;
            spot2.penumbra = 0.5;
            spot2.decay = 1.6;
            spot2.distance = 22;
            scene.add(spot2);
            scene.add(spot2.target);

            const key = new THREE.DirectionalLight(0xfff0e0, 2.5);
            key.position.set(-5, 8, 4);
            scene.add(key);

            const fill = new THREE.DirectionalLight(0x4488ff, 1.0);
            fill.position.set(6, 4, -2);
            scene.add(fill);

            const rim = new THREE.DirectionalLight(0xff1122, 2.5);
            rim.position.set(0, 3, -8);
            scene.add(rim);

            const underbody = new THREE.PointLight(0xe8001d, 5, 5);
            underbody.position.set(0, -0.15, 0);
            scene.add(underbody);

            /* ── Floor + platform ─────────────────────────────── */
            const floorGeo = new THREE.PlaneGeometry(40, 40);
            const floorMat = new THREE.MeshStandardMaterial({
                color: 0x0a0a0f, metalness: 0.9, roughness: 0.3,
            });
            const floor = new THREE.Mesh(floorGeo, floorMat);
            floor.rotation.x = -Math.PI / 2;
            floor.receiveShadow = true;
            scene.add(floor);

            const discMat = new THREE.MeshStandardMaterial({
                color: 0x1a0005,
                emissive: new THREE.Color(0xe8001d),
                emissiveIntensity: 0.25,
                metalness: 0.8, roughness: 0.2,
            });
            const disc = new THREE.Mesh(new THREE.CylinderGeometry(3.2, 3.2, 0.04, 64), discMat);
            disc.position.y = 0.01;
            disc.receiveShadow = true;
            scene.add(disc);

            const ringMat = new THREE.MeshStandardMaterial({
                color: 0xe8001d,
                emissive: new THREE.Color(0xe8001d),
                emissiveIntensity: 1.2,
            });
            const ring = new THREE.Mesh(new THREE.TorusGeometry(3.2, 0.06, 8, 80), ringMat);
            ring.rotation.x = Math.PI / 2;
            ring.position.y = 0.04;
            scene.add(ring);

            scene.add(new THREE.GridHelper(30, 30, 0x1a001a, 0x0e000e));

            /* ── Load GLB ─────────────────────────────────────── */
            const loader = new GLTFLoader();
            const gltf = await loader.loadAsync('assets/car_low_poly.glb');
            const modelRoot = gltf.scene;

            // Step 1: SolidWorks Z-up → Three.js Y-up
            modelRoot.rotation.x = -Math.PI / 2;

            // Step 2: Auto-level — detect and correct the car's pitch
            // Find whether the car's length runs along world X or world Z
            const rawBox  = new THREE.Box3().setFromObject(modelRoot);
            const rawSize = rawBox.getSize(new THREE.Vector3());
            const alongX  = rawSize.x >= rawSize.z;          // true → nose axis is ±X
            const fwdMin  = alongX ? rawBox.min.x : rawBox.min.z;
            const fwdMax  = alongX ? rawBox.max.x : rawBox.max.z;
            const zone    = (fwdMax - fwdMin) * 0.18;        // sample 18% at each end

            // Minimum Y at each end (lowest geometry = likely wheel/ground contact)
            let yMinEnd = Infinity, yMaxEnd = Infinity;
            modelRoot.traverse((n: any) => {
                if (!n.isMesh) return;
                const nb = new THREE.Box3().setFromObject(n);
                const c: number = alongX
                    ? (nb.min.x + nb.max.x) / 2
                    : (nb.min.z + nb.max.z) / 2;
                if (c < fwdMin + zone) yMinEnd = Math.min(yMinEnd, nb.min.y);
                if (c > fwdMax - zone) yMaxEnd = Math.min(yMaxEnd, nb.min.y);
            });

            if (isFinite(yMinEnd) && isFinite(yMaxEnd)) {
                // dy > 0 → min-end is higher; dy < 0 → min-end is lower
                const dy   = yMinEnd - yMaxEnd;
                const span = (fwdMax - zone / 2) - (fwdMin + zone / 2);
                // Correction angle and axis (world-space premultiply on the quaternion)
                // alongX:  correct around world +Z  (positive angle lifts +X end)
                // !alongX: correct around world +X  (positive angle lifts -Z end, so negate)
                const corrAngle = alongX ?  Math.atan2(dy, span)
                                         : -Math.atan2(dy, span);
                const corrAxis  = new THREE.Vector3(alongX ? 0 : 1, 0, alongX ? 1 : 0);
                const qLevel    = new THREE.Quaternion().setFromAxisAngle(corrAxis, corrAngle);
                modelRoot.quaternion.premultiply(qLevel);
            }

            // Step 3: Wrap in a group so animation yaw never fights the leveling
            const carGroup = new THREE.Group();
            carGroup.add(modelRoot);
            scene.add(carGroup);

            // Step 4: Auto-fit the group to the platform
            const bbox       = new THREE.Box3().setFromObject(carGroup);
            const bboxSize   = bbox.getSize(new THREE.Vector3());
            const bboxCenter = bbox.getCenter(new THREE.Vector3());
            const scaleFactor = 5 / Math.max(bboxSize.x, bboxSize.y, bboxSize.z);
            carGroup.scale.setScalar(scaleFactor);
            carGroup.position.sub(bboxCenter.multiplyScalar(scaleFactor));
            carGroup.position.y += bboxSize.y * scaleFactor * 0.5 + 0.05;

            modelRoot.traverse((node: any) => {
                if (node.isMesh) {
                    node.castShadow = true;
                    node.receiveShadow = true;
                }
            });

            /* ── Subsystem view logic ─────────────────────────── */
            const allMeshes: any[] = [];
            const originalMaterials  = new Map<any, any>();
            const highlightMaterials = new Map<any, any>();

            modelRoot.traverse((node: any) => {
                if (!node.isMesh) return;
                allMeshes.push(node);
                // Clone so each mesh can be modified independently
                const cloneMat = (m: any) => {
                    const c = m.clone();
                    c.depthWrite = true;
                    return c;
                };
                const orig = Array.isArray(node.material)
                    ? node.material.map(cloneMat)
                    : cloneMat(node.material);
                node.material = orig;
                originalMaterials.set(node, orig);

                // Pre-compute emissive-highlighted version for selected subsystem
                const addEmissive = (m: any) => {
                    const h = m.clone();
                    if (h.emissive) h.emissive.set(0.18, 0, 0);
                    h.emissiveIntensity = 1;
                    return h;
                };
                highlightMaterials.set(node,
                    Array.isArray(orig) ? orig.map(addEmissive) : addEmissive(orig)
                );
            });

            // Ghost: light gray silhouette for non-selected subsystem parts
            const ghostMat = new THREE.MeshStandardMaterial({
                color: 0x22223a,
                metalness: 0.15,
                roughness: 0.85,
                transparent: true,
                opacity: 0.38,
                depthWrite: false,
            });

            applyView = (view: string) => {
                for (const mesh of allMeshes) {
                    if (view === 'FULL CAR') {
                        mesh.material = originalMaterials.get(mesh);
                        mesh.renderOrder = 0;
                        continue;
                    }
                    let nameChain = mesh.name;
                    let p: any = mesh.parent;
                    while (p) { nameChain += ' ' + p.name; p = p.parent; }
                    const matched = (SUBSYSTEM_PATTERNS[view]?.test(nameChain) ?? false)
                                && !(SUBSYSTEM_EXCLUDE[view]?.test(nameChain) ?? false);
                    if (matched) {
                        mesh.material = highlightMaterials.get(mesh);
                        mesh.renderOrder = 0;
                    } else {
                        mesh.material = ghostMat;
                        mesh.renderOrder = 1;
                    }
                }
            };

            // Capture the bbox-centered position so the animate loop can lock to it.
            // (bbox centering already moved the car's geometric center to near-origin;
            // locking prevents any per-frame drift from transparent depth sorting.)
            const fixedX = carGroup.position.x;
            const fixedZ = carGroup.position.z;

            loadingDone = true;

            /* ── Resize ───────────────────────────────────────── */
            function onResize() {
                const cw = canvas.clientWidth;
                const ch = canvas.clientHeight;
                camera.aspect = cw / ch;
                camera.updateProjectionMatrix();
                renderer.setSize(cw, ch, false);
            }
            window.addEventListener('resize', onResize);

            /* ── Animate ──────────────────────────────────────── */
            let t = 0;
            function animate() {
                animId = requestAnimationFrame(animate);
                t += 0.005;
                carGroup.position.x = fixedX;
                carGroup.position.z = fixedZ;
                (ring.material as any).emissiveIntensity = 0.8 + 0.4 * Math.sin(t * 2);
                underbody.intensity = 3 + 1.5 * Math.sin(t * 2.5);
                controls.update();
                renderer.render(scene, camera);
            }
            animate();

            return () => { window.removeEventListener('resize', onResize); };
        })();

        return () => {
            cancelAnimationFrame(animId);
            if (renderer) renderer.dispose();
        };
    });
</script>

<!-- ── Page shell ──────────────────────────────────────────────────── -->
<div class="car-page">

    <!-- HEADER -->
    <header class="top-bar">
        <div class="header-left">
            <div class="brand">
                <span class="brand-arg">ARG</span><span class="brand-num">26</span>
            </div>
            <nav class="nav-tabs">
                <a href="/" class="nav-tab">TELEMETRY</a>
                <a href="/car" class="nav-tab active">CAR</a>
            </nav>
        </div>
        <div class="header-right">
            <span class="header-meta">FSAE · CORNELL RACING</span>
        </div>
    </header>

    <!-- VIEWER -->
    <div class="viewer-shell">

        <!-- LEFT STATS -->
        <div class="stats-panel stats-left">
            <div class="car-title">
                <span class="car-name">ARG<span class="red">26</span></span>
                <span class="car-sub">FORMULA SAE · 2026</span>
            </div>
            {#each carStats.left as s}
                <div class="stat-card">
                    <span class="stat-label">{s.label}</span>
                    <span class="stat-value">{s.value}</span>
                    <div class="stat-bar">
                        <div class="stat-fill"></div>
                    </div>
                </div>
            {/each}
        </div>

        <!-- 3D CANVAS -->
        <div class="canvas-wrap">
            {#if !loadingDone}
                <div class="loader">
                    <span class="loader-text">LOADING MODEL</span>
                    <div class="loader-bar"><div class="loader-fill"></div></div>
                </div>
            {/if}
            <canvas bind:this={canvas}></canvas>
            <div class="canvas-hint">
                <span>DRAG</span> to orbit &nbsp;·&nbsp; <span>SCROLL</span> to zoom
            </div>
        </div>

    </div>

    <!-- BOTTOM SELECTOR BAR -->
    <div class="selector-bar">
        <div class="selector-label">SELECT VIEW</div>
        {#each VIEWS as view}
            <button
                class="sel-btn"
                class:sel-active={selectedView === view}
                onclick={() => selectView(view)}
            >{view}</button>
        {/each}
    </div>
</div>

<style>
/* ── Page wrapper ────────────────────────────────────────────────── */
.car-page {
    display: flex;
    flex-direction: column;
    height: 100vh;
    width: 100vw;
    overflow: hidden;
    background: #060608;
    color: #f0f0f4;
    font-family: 'Rajdhani', 'Share Tech Mono', monospace;
}

/* ── Header (reused style) ───────────────────────────────────────── */
.top-bar {
    flex-shrink: 0;
    height: 52px;
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding: 0 24px;
    background: #040406;
    border-bottom: 1px solid #16161e;
    position: relative;
    z-index: 10;
}

.top-bar::before {
    content: '';
    position: absolute;
    top: 0; left: 0; right: 0;
    height: 2px;
    background: linear-gradient(90deg, #e8001d 0%, transparent 60%);
}

.header-left { display: flex; align-items: center; gap: 20px; }

.brand { display: flex; align-items: baseline; }

.brand-arg {
    font-size: 24px;
    font-weight: 700;
    color: #f0f0f4;
    letter-spacing: 2px;
}

.brand-num {
    font-size: 24px;
    font-weight: 700;
    color: #e8001d;
}

.nav-tabs { display: flex; align-items: stretch; gap: 2px; height: 52px; }

.nav-tab {
    display: flex;
    align-items: center;
    padding: 0 18px;
    font-size: 16px;
    font-weight: 700;
    letter-spacing: 3px;
    text-transform: uppercase;
    text-decoration: none;
    color: #888899;
    border-bottom: 2px solid transparent;
    transition: color 0.15s, border-color 0.15s;
}

.nav-tab:hover { color: #d0d0e0; }

.nav-tab.active { color: #f0f0f4; border-bottom: 2px solid #e8001d; }

.header-right { display: flex; align-items: center; }

.header-meta {
    font-family: 'Rajdhani', monospace;
    font-size: 14px;
    font-weight: 700;
    letter-spacing: 3px;
    color: #aaaabc;
    text-transform: uppercase;
}

/* ── Viewer shell ────────────────────────────────────────────────── */
.viewer-shell {
    flex: 1;
    display: flex;
    min-height: 0;
    background:
        radial-gradient(ellipse 60% 50% at 50% 60%, rgba(232,0,29,0.07) 0%, transparent 70%),
        #060608;
}

/* ── Stats panels ────────────────────────────────────────────────── */
.stats-panel {
    flex-shrink: 0;
    width: 220px;
    display: flex;
    flex-direction: column;
    justify-content: center;
    gap: 18px;
    padding: 24px 20px;
    background: rgba(255,255,255,0.02);
    border-right: 1px solid #13131a;
}


.car-title {
    display: flex;
    flex-direction: column;
    gap: 2px;
    margin-bottom: 8px;
}

.car-name {
    font-size: 38px;
    font-weight: 700;
    letter-spacing: 2px;
    line-height: 1;
}

.red { color: #e8001d; }

.car-sub {
    font-family: 'Share Tech Mono', monospace;
    font-size: 11px;
    letter-spacing: 3px;
    color: #8888a8;
    text-transform: uppercase;
}


.stat-card { display: flex; flex-direction: column; gap: 4px; }

.stat-label {
    font-family: 'Share Tech Mono', monospace;
    font-size: 11px;
    letter-spacing: 2px;
    color: #8888a8;
    text-transform: uppercase;
}

.stat-value {
    font-size: 22px;
    font-weight: 700;
    color: #f0f0f4;
    letter-spacing: 1px;
}

.stat-bar {
    height: 2px;
    background: #111118;
    width: 100%;
}

.stat-fill {
    height: 100%;
    width: 70%;
    background: linear-gradient(90deg, #e8001d, rgba(232,0,29,0.3));
}

/* ── Canvas ──────────────────────────────────────────────────────── */
.canvas-wrap {
    flex: 1;
    position: relative;
    overflow: hidden;
}

canvas {
    width: 100% !important;
    height: 100% !important;
    display: block;
}

.canvas-hint {
    position: absolute;
    bottom: 14px;
    left: 50%;
    transform: translateX(-50%);
    font-family: 'Share Tech Mono', monospace;
    font-size: 11px;
    letter-spacing: 2px;
    color: #7070a0;
    text-transform: uppercase;
    pointer-events: none;
    white-space: nowrap;
}

.canvas-hint span { color: #c0c0d8; }

/* ── Loading overlay ─────────────────────────────────────────────── */
.loader {
    position: absolute;
    inset: 0;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    gap: 16px;
    background: #060608;
    z-index: 10;
}

.loader-text {
    font-family: 'Share Tech Mono', monospace;
    font-size: 11px;
    letter-spacing: 4px;
    color: #e8001d;
    text-transform: uppercase;
}

.loader-bar {
    width: 200px;
    height: 2px;
    background: #111118;
}

.loader-fill {
    height: 100%;
    background: #e8001d;
    animation: load-progress 1.2s ease-in-out infinite;
}

@keyframes load-progress {
    0%   { width: 0%; margin-left: 0; }
    50%  { width: 60%; margin-left: 20%; }
    100% { width: 0%; margin-left: 100%; }
}

/* ── Selector bar ────────────────────────────────────────────────── */
.selector-bar {
    flex-shrink: 0;
    height: 54px;
    display: flex;
    align-items: center;
    gap: 4px;
    padding: 0 20px;
    background: #040406;
    border-top: 1px solid #13131a;
}

.selector-label {
    font-family: 'Share Tech Mono', monospace;
    font-size: 11px;
    font-weight: 600;
    letter-spacing: 3px;
    color: #8888a8;
    text-transform: uppercase;
    margin-right: 12px;
    flex-shrink: 0;
}

.sel-btn {
    padding: 6px 16px;
    background: transparent;
    border: 1px solid #2a2a38;
    color: #8888a8;
    font-family: 'Rajdhani', monospace;
    font-size: 14px;
    font-weight: 600;
    letter-spacing: 2px;
    text-transform: uppercase;
    cursor: pointer;
    transition: border-color 0.15s, color 0.15s, background 0.15s;
}

.sel-btn:hover {
    border-color: #e8001d;
    color: #f0f0f4;
    background: rgba(232, 0, 29, 0.06);
}

.sel-active {
    border-color: #e8001d !important;
    color: #f0f0f4 !important;
    background: rgba(232, 0, 29, 0.08) !important;
}
</style>
