<script lang="ts">
    import { BACKEND_ROUTE, type TelemInfo } from '$lib/types'
    import { onMount, tick } from 'svelte';

    import Speedometer from '$lib/components/speedometer.svelte';
    import Map from '$lib/components/map.svelte';
    import AccelerationGauge from '$lib/components/acceleration_gauge.svelte';
    import AccelChart from '$lib/components/accel_chart.svelte';
    import SpeedChart from '$lib/components/speed_chart.svelte';
    import EcuState from '$lib/components/ecu_state.svelte';
    import BmsFault from '$lib/components/bms_fault.svelte';
    import Cells from '$lib/components/cells.svelte';
    import PackVoltage from '$lib/components/pack_voltage.svelte';
    import WheelData from '$lib/components/wheel_data.svelte';
    import BetterMap from '$lib/components/better_map.svelte';
    import PowerChart from '$lib/components/power_chart.svelte';
    import FourCornerTemps from '$lib/components/four_corner_temps.svelte';
    import CurrentSensor from '$lib/components/current_sensor.svelte';
    import MergedChart from '$lib/components/merged_chart.svelte';
    import type { Panel } from '$lib/components/merged_chart.svelte';

    /* ── Tile definitions (default layout) ─────────────────────────── */
    type Tile = {
        id: string;
        label: string;
        category: string;
        visible: boolean;
        w: number;
        h: number;
        minW: number;
        minH: number;
        el: HTMLElement | null;
    };

    const CATEGORIES = ['Motion', 'Charts', 'Position', 'Battery', 'Temperature', 'System'];

    const DEFAULT_TILES: Omit<Tile, 'el'>[] = [
        // Motion — alphabetical
        { id: 'accel_gauge',    label: 'Acceleration',         category: 'Motion',       visible: true,  w: 2, h: 1, minW: 2, minH: 1 },
        { id: 'speedometer',    label: 'Speedometer',          category: 'Motion',       visible: true,  w: 3, h: 2, minW: 2, minH: 2 },
        { id: 'wheel_data',     label: 'Wheel Data',           category: 'Motion',       visible: true,  w: 4, h: 2, minW: 3, minH: 2 },
        // Charts — alphabetical
        { id: 'accel_chart',    label: 'Accel Chart',          category: 'Charts',       visible: true,  w: 4, h: 2, minW: 3, minH: 2 },
        { id: 'current',        label: 'Current Sensor Chart', category: 'Charts',       visible: true,  w: 4, h: 2, minW: 3, minH: 2 },
        { id: 'power_chart',    label: 'Power Chart',          category: 'Charts',       visible: true,  w: 4, h: 2, minW: 3, minH: 2 },
        { id: 'speed_chart',    label: 'Speed Chart',          category: 'Charts',       visible: true,  w: 4, h: 2, minW: 3, minH: 2 },
        { id: 'merged_chart',   label: 'Merged Chart',         category: 'Charts',       visible: false, w: 8, h: 5, minW: 4, minH: 3 },
        // Position
        { id: 'map',            label: 'Map',                  category: 'Position',     visible: true,  w: 5, h: 2, minW: 3, minH: 2 },
        // Battery
        { id: 'bms_fault',      label: 'BMS Fault',            category: 'Battery',      visible: true,  w: 2, h: 1, minW: 2, minH: 1 },
        { id: 'cells',          label: 'Cell Data',            category: 'Battery',      visible: true,  w: 3, h: 2, minW: 3, minH: 2 },
        { id: 'pack_voltage',   label: 'Pack Voltage',         category: 'Battery',      visible: true,  w: 2, h: 1, minW: 2, minH: 1 },
        // Temperature
        { id: 'motor_temps',    label: 'Motor Temps',          category: 'Temperature',  visible: true,  w: 4, h: 2, minW: 3, minH: 2 },
        { id: 'inv_cp_temps',   label: 'Inverter Coldplate',   category: 'Temperature',  visible: true,  w: 4, h: 2, minW: 3, minH: 2 },
        { id: 'inv_igbt_temps', label: 'Inverter IGBT',        category: 'Temperature',  visible: true,  w: 4, h: 2, minW: 3, minH: 2 },
        // System
        { id: 'ecu_state',      label: 'ECU State',            category: 'System',       visible: true,  w: 2, h: 1, minW: 2, minH: 1 },
    ];

    /* Load saved visibility from localStorage (before grid init) */
    function loadSavedVisibility(): Record<string, boolean> {
        try {
            const raw = localStorage.getItem('tile-visibility');
            if (raw) return JSON.parse(raw);
        } catch (_) {}
        return {};
    }

    const savedVis = loadSavedVisibility();

    let tiles = $state<Tile[]>(
        DEFAULT_TILES.map(t => ({
            ...t,
            visible: t.id === 'merged_chart' ? false : (t.id in savedVis ? savedVis[t.id] : t.visible),
            el: null,
        }))
    );

    let sidebarOpen = $state(true);
    let connected = $state(false);
    let grid: any = null;

    /* ── Merge chart state ──────────────────────────────────────────── */
    let mergeActive = $state(false);
    let mergeSelection = $state<string[]>([]);
    let showMergePopover = $state(false);

    /* ── Telemetry readings ─────────────────────────────────────────── */
    let readings = $state<{
        position: TelemInfo[];
        velocity: TelemInfo[];
        accel: TelemInfo[];
        ecuState: TelemInfo[];
        BMSFaultCode: TelemInfo[];
        packVoltage: TelemInfo[];
        maxCellTemp: TelemInfo[];
        cellVoltages: TelemInfo[];
        fr_motor_temp: TelemInfo[];
        fl_motor_temp: TelemInfo[];
        rr_motor_temp: TelemInfo[];
        rl_motor_temp: TelemInfo[];
        fr_inv_temp: TelemInfo[];
        fl_inv_temp: TelemInfo[];
        rr_inv_temp: TelemInfo[];
        rl_inv_temp: TelemInfo[];
        fr_igbt_temp: TelemInfo[];
        fl_igbt_temp: TelemInfo[];
        rr_igbt_temp: TelemInfo[];
        rl_igbt_temp: TelemInfo[];
        tractive_current: TelemInfo[];
        current_sensor_temp: TelemInfo[];
        fr_torque_request: TelemInfo[];
        fl_torque_request: TelemInfo[];
        rr_torque_request: TelemInfo[];
        rl_torque_request: TelemInfo[];
        fr_rpm: TelemInfo[];
        fl_rpm: TelemInfo[];
        rr_rpm: TelemInfo[];
        rl_rpm: TelemInfo[];
        power: TelemInfo[];
    }>({
        position:    [],
        velocity:    [{ telem_type: 'velocity',       timestamp: 0, value: [0, 0, 0] }],
        accel:       [{ telem_type: 'acceleration',   timestamp: 0, value: [0, 0, 0] }],
        ecuState:    [],
        BMSFaultCode:[{ telem_type: 'bms_fault_code', timestamp: 0, value: [0] }],
        packVoltage: [{ telem_type: 'pack_voltage',   timestamp: 0, value: [0] }],
        maxCellTemp: [{ telem_type: 'max_cell_temp',  timestamp: 0, value: [0] }],
        cellVoltages:[{ telem_type: 'cell_voltages',  timestamp: 0, value: [0, 0] }],
        fr_motor_temp: [{ telem_type: 'fr_motor_temp', timestamp: 0, value: [0] }],
        fl_motor_temp: [{ telem_type: 'fl_motor_temp', timestamp: 0, value: [0] }],
        rr_motor_temp: [{ telem_type: 'rr_motor_temp', timestamp: 0, value: [0] }],
        rl_motor_temp: [{ telem_type: 'rl_motor_temp', timestamp: 0, value: [0] }],
        fr_inv_temp: [{ telem_type: 'fr_inv_temp', timestamp: 0, value: [0] }],
        fl_inv_temp: [{ telem_type: 'fl_inv_temp', timestamp: 0, value: [0] }],
        rr_inv_temp: [{ telem_type: 'rr_inv_temp', timestamp: 0, value: [0] }],
        rl_inv_temp: [{ telem_type: 'rl_inv_temp', timestamp: 0, value: [0] }],
        fr_igbt_temp: [{ telem_type: 'fr_igbt_temp', timestamp: 0, value: [0] }],
        fl_igbt_temp: [{ telem_type: 'fl_igbt_temp', timestamp: 0, value: [0] }],
        rr_igbt_temp: [{ telem_type: 'rr_igbt_temp', timestamp: 0, value: [0] }],
        rl_igbt_temp: [{ telem_type: 'rl_igbt_temp', timestamp: 0, value: [0] }],
        tractive_current: [{ telem_type: 'tractive_current', timestamp: 0, value: [0] }],
        current_sensor_temp: [{ telem_type: 'current_sensor_temp', timestamp: 0, value: [0] }],
        fr_torque_request: [],
        fl_torque_request: [],
        rr_torque_request: [],
        rl_torque_request: [],
        fr_rpm: [],
        fl_rpm: [],
        rr_rpm: [],
        rl_rpm: [],
        power: [{ telem_type: 'power', timestamp: 0, value: [0] }],
    });

    /* ── Persistence helpers ────────────────────────────────────────── */
    function saveVisibility() {
        const map: Record<string, boolean> = {};
        for (const t of tiles) {
            if (t.id !== 'merged_chart') map[t.id] = t.visible;
        }
        localStorage.setItem('tile-visibility', JSON.stringify(map));
    }

    function saveLayout() {
        if (grid) {
            // saveContent=false: don't save innerHTML — GridStack would restore it via
            // el.textContent which entity-encodes the HTML, corrupting it each visit.
            localStorage.setItem('gs-layout', JSON.stringify(grid.save(false)));
        }
    }

    /* ── Tile toggle ────────────────────────────────────────────────── */
    async function toggleTile(tile: Tile) {
        tile.visible = !tile.visible;
        saveVisibility();
        if (!grid || !tile.el) return;

        if (tile.visible) {
            tile.el.style.display = '';
            await tick();
            grid.makeWidget(tile.el);
        } else {
            grid.removeWidget(tile.el, false);
            tile.el.style.display = 'none';
        }
        grid.compact();
        saveLayout();
    }

    function getLastOrDefault(val: TelemInfo[], defaultVal: number[]) {
        return val.length == 0 ? defaultVal : val[val.length-1].value
    }
    
    function getLastSingular(val: TelemInfo[]) {
        return getLastOrDefault(val, [0])[0]
    }

    /* ── Reset to defaults ──────────────────────────────────────────── */
    async function resetLayout() {
        localStorage.removeItem('gs-layout');
        localStorage.removeItem('tile-visibility');

        mergeActive = false;
        mergeSelection = [];

        for (const tile of tiles) {
            const def = DEFAULT_TILES.find(d => d.id === tile.id)!;
            tile.visible = tile.id === 'merged_chart' ? false : def.visible;
        }

        if (grid) {
            // Show tiles that should be visible, hide ones that shouldn't
            for (const tile of tiles) {
                if (!tile.el) continue;
                if (tile.visible && tile.el.style.display === 'none') {
                    tile.el.style.display = '';
                    grid.makeWidget(tile.el);
                } else if (!tile.visible && tile.el.style.display !== 'none') {
                    grid.removeWidget(tile.el, false);
                    tile.el.style.display = 'none';
                }
            }
            await tick();
            // Reset sizes to defaults
            const defaultItems = DEFAULT_TILES
                .filter(t => t.id !== 'merged_chart')
                .map(t => ({ id: t.id, w: t.w, h: t.h, x: undefined, y: undefined }));
            grid.load(defaultItems, false);
            grid.compact();
            saveLayout();
        }
    }

    /* ── Merge chart helpers ────────────────────────────────────────── */
    function toggleMergeSelection(id: string) {
        if (mergeSelection.includes(id)) {
            mergeSelection = mergeSelection.filter(x => x !== id);
        } else {
            mergeSelection = [...mergeSelection, id];
        }
    }

    async function toggleMerge() {
        if (mergeActive) {
            // SPLIT — restore individual tiles, hide merged
            const mergedTile = tiles.find(t => t.id === 'merged_chart')!;
            if (grid && mergedTile.el) {
                grid.removeWidget(mergedTile.el, false);
                mergedTile.el.style.display = 'none';
            }
            mergedTile.visible = false;
            // Mark visible first so Svelte's style binding removes display:none
            for (const tile of tiles) {
                if (mergeSelection.includes(tile.id) && tile.el) {
                    tile.visible = true;
                    tile.el.style.display = '';
                }
            }
            await tick();
            for (const tile of tiles) {
                if (mergeSelection.includes(tile.id) && tile.el) {
                    grid?.makeWidget(tile.el);
                }
            }
            grid?.compact();
            mergeActive = false;
        } else {
            // MERGE — hide selected tiles, show merged
            for (const tile of tiles) {
                if (mergeSelection.includes(tile.id) && tile.el) {
                    if (grid) grid.removeWidget(tile.el, false);
                    tile.el.style.display = 'none';
                    tile.visible = false;  // track state so SPLIT can restore properly
                }
            }
            const mergedTile = tiles.find(t => t.id === 'merged_chart')!;
            mergedTile.visible = true;
            if (mergedTile.el) {
                mergedTile.el.style.display = '';
                await tick();
                grid?.makeWidget(mergedTile.el);
            }
            grid?.compact();
            mergeActive = true;
            showMergePopover = false;
        }
        saveLayout();
    }

    /* ── Data parsing ───────────────────────────────────────────────── */
    function parseData(data: any) {
        switch (data.telem_type) {
            case 'position':       readings.position.push(data);     break;
            case 'velocity':       readings.velocity.push(data);     break;
            case 'acceleration':   readings.accel.push(data);        break;
            case 'state':          readings.ecuState.push(data);     break;
            case 'bms_fault_code': readings.BMSFaultCode.push(data); break;
            case 'pack_voltage':   readings.packVoltage.push(data);  break;
            case 'max_cell_temp':  readings.maxCellTemp.push(data);  break;
            case 'cell_voltages':  readings.cellVoltages.push(data); break;
            case 'fr_motor_temp':  readings.fr_motor_temp.push(data); break;
            case 'fl_motor_temp':  readings.fl_motor_temp.push(data); break;
            case 'rr_motor_temp':  readings.rr_motor_temp.push(data); break;
            case 'rl_motor_temp':  readings.rl_motor_temp.push(data); break;
            case 'fr_inv_temp':  readings.fr_inv_temp.push(data); break;
            case 'fl_inv_temp':  readings.fl_inv_temp.push(data); break;
            case 'rr_inv_temp':  readings.rr_inv_temp.push(data); break;
            case 'rl_inv_temp':  readings.rl_inv_temp.push(data); break;
            case 'fr_igbt_temp':  readings.fr_igbt_temp.push(data); break;
            case 'fl_igbt_temp':  readings.fl_igbt_temp.push(data); break;
            case 'rr_igbt_temp':  readings.rr_igbt_temp.push(data); break;
            case 'rl_igbt_temp':  readings.rl_igbt_temp.push(data); break;
            case 'tractive_current':  readings.tractive_current.push(data); break;
            case 'current_sensor_temp':  readings.current_sensor_temp.push(data); break;
            case 'fr_torque_request':  readings.fr_torque_request.push(data); break;
            case 'fl_torque_request':  readings.fl_torque_request.push(data); break;
            case 'rr_torque_request':  readings.rr_torque_request.push(data); break;
            case 'rl_torque_request':  readings.rl_torque_request.push(data); break;
            case 'fr_rpm':  readings.fr_rpm.push(data); break;
            case 'fl_rpm':  readings.fl_rpm.push(data); break;
            case 'rr_rpm':  readings.rr_rpm.push(data); break;
            case 'rl_rpm':  readings.rl_rpm.push(data); break;
            case 'power':  readings.power.push(data); break;
        }
    }

    /* ── Mount ──────────────────────────────────────────────────────── */
    onMount(() => {
        let es: EventSource | null = null;

        (async () => {
            const { GridStack } = await import('gridstack');
            await tick();

            grid = GridStack.init(
                {
                    cellHeight: 160,
                    column: 12,
                    animate: true,
                    margin: 8,
                    float: false,
                    resizable: { handles: 'se' },
                },
                '#grid-container'
            );

            // Restore saved layout, stripping any saved `content` so GridStack never
            // calls el.textContent = html (which entity-encodes the HTML each visit).
            try {
                const raw = localStorage.getItem('gs-layout');
                if (raw) {
                    const savedLayout = JSON.parse(raw);
                    const visible = tiles.filter(t => t.visible).map(t => t.id);
                    const filtered = savedLayout
                        .filter((item: any) => visible.includes(item.id))
                        .map(({ content: _, ...rest }: any) => rest);
                    if (filtered.length) grid.load(filtered, false);
                }
            } catch (_) {}

            // GridStack.init adds ALL grid-stack-item elements as active widgets,
            // even hidden ones. Explicitly remove tiles that start hidden so they
            // don't appear in the grid until activated (e.g. merged_chart).
            for (const tile of tiles) {
                if (!tile.visible && tile.el) {
                    grid.removeWidget(tile.el, false);
                }
            }

            // Save on drag/resize stop
            grid.on('dragstop resizestop', saveLayout);

            // SSE
            try {
                const res = await fetch(BACKEND_ROUTE + '/current');
                // Items is an object!!!
                const items = await res.json();
                console.log(items)
                Object.keys(items).forEach((key) => {
                    items[key].forEach((data: string) => parseData(JSON.parse(data)));
                })
            } catch (_) {}

            es = new EventSource(BACKEND_ROUTE + '/stream');
            es.addEventListener('data_update', (e) => {
                connected = true;
                parseData(JSON.parse((e as MessageEvent).data));
            });
            es.addEventListener('clear_data', () => {
                readings.position.length = 0
                readings.velocity.length = 0
                readings.accel.length = 0
                readings.ecuState.length = 0
                readings.BMSFaultCode.length = 0
                readings.packVoltage.length = 0
                readings.maxCellTemp.length = 0
                readings.cellVoltages.length = 0
                readings.fr_motor_temp.length = 0
                readings.fl_motor_temp.length = 0
                readings.rr_motor_temp.length = 0
                readings.rl_motor_temp.length = 0
                readings.fr_inv_temp.length = 0
                readings.fl_inv_temp.length = 0
                readings.rr_inv_temp.length = 0
                readings.rl_inv_temp.length = 0
                readings.fr_igbt_temp.length = 0
                readings.fl_igbt_temp.length = 0
                readings.rr_igbt_temp.length = 0
                readings.rl_igbt_temp.length = 0
                readings.tractive_current.length = 0
                readings.current_sensor_temp.length = 0
            });
            es.onerror = () => { connected = false; };
        })();

        return () => {
            if (es) es.close();
            if (grid) grid.destroy(false);
        };
    });

    const last = <T,>(arr: T[]) => arr[arr.length - 1];

    /* ── Car status derived from telemetry ──────────────────────────── */
    // 'standby' = no signal | 'live' = radio only | 'idle' = HV on, parked | 'drive' = moving
    let packV     = $derived(last(readings.packVoltage).value[0]);
    let vel       = $derived(last(readings.velocity).value);
    let acc       = $derived(last(readings.accel).value);
    let carOn     = $derived(connected && packV > 300);
    let speed     = $derived(Math.sqrt((vel[0] ?? 0) ** 2 + (vel[1] ?? 0) ** 2 + (vel[2] ?? 0) ** 2));
    let accelMag  = $derived(Math.sqrt((acc[0] ?? 0) ** 2 + (acc[1] ?? 0) ** 2 + (acc[2] ?? 0) ** 2));
    let carMoving = $derived(speed > 2 || accelMag > 0.3);
    let status = $state("OFFLINE")
    $effect(() => {
        let ecu_state = readings.ecuState.length == 0 ? -1 : last(readings.ecuState).value[0]
        switch (ecu_state){
            case 0:
                status = "RESET"
                break;
            case 1:
                status = "INV_READY"
                break;
            case 2:
                status = "TS_ACTIVE"
                break;
            case 3:
                status = "BRAKES_ENGAGED"
                break;
            case 4:
                status = "RTDS"
                break;
            case 5:
                status = "RTD"
                break;
            case 6:
                status = "APPS_FAULT"
                break;
            case 7:
                status = "BRAKE_FAULT"
                break;
            case 8:
                status = "PANIC_STOP"
                break;
            case 9:
                status = "INV_FAULT_DRIVE"
                break;
            case 10:
                status = "INV_FAULT_STATIC"
                break;
        }
    })
    let carStatus = $derived(status);

    /* ── Derived data for merged chart ─────────────────────────────── */
    let speedData = $derived(
        readings.velocity.map(x => ({
            telem_type: 'speed',
            timestamp: x.timestamp,
            value: [Math.sqrt((x.value[0]??0)**2 + (x.value[1]??0)**2 + (x.value[2]??0)**2) * 3.6],
        } satisfies import('$lib/types').TelemInfo))
    );

    let mergePanels = $derived(
        mergeSelection.map(id => {
            if (id === 'speed_chart') return {
                title: 'Speed', unit: 'km/h',
                datasets: [{ label: 'Speed', color: '#4488ff', data: speedData, valueIndex: 0 }],
            } satisfies Panel;
            if (id === 'accel_chart') return {
                title: 'Acceleration', unit: 'm/s²',
                datasets: [
                    { label: 'X', color: '#e8001d', data: readings.accel, valueIndex: 0 },
                    { label: 'Y', color: '#00dd88', data: readings.accel, valueIndex: 1 },
                    { label: 'Z', color: '#ffaa00', data: readings.accel, valueIndex: 2 },
                ],
            } satisfies Panel;
            if (id === 'current') return {
                title: 'Current', unit: 'A',
                datasets: [{ label: 'Tractive', color: '#4488ff', data: readings.tractive_current, valueIndex: 0 }],
            } satisfies Panel;
            if (id === 'power_chart') return {
                title: 'Power', unit: 'W',
                datasets: [{ label: 'Power', color: '#e8001d', data: readings.power, valueIndex: 0 }],
            } satisfies Panel;
            return null;
        }).filter(p => p !== null) as Panel[]
    );
</script>

<!-- ── Layout shell ──────────────────────────────────────────────────── -->
<div class="layout" class:sidebar-open={sidebarOpen}>

    <!-- ── LEFT SIDEBAR ── -->
    <aside class="sidebar">
        <button class="sidebar-toggle" onclick={() => (sidebarOpen = !sidebarOpen)} aria-label="Toggle sidebar">
            <span class="toggle-arrow">{sidebarOpen ? '◀' : '▶'}</span>
        </button>

        <div class="sidebar-body">
            <div class="sidebar-header">
                <span class="sidebar-title">DATA<br/>FEEDS</span>
            </div>

            {#each CATEGORIES as cat}
                {@const catTiles = tiles.filter(t => t.category === cat && t.id !== 'merged_chart')}
                <div class="sidebar-section">
                    <div class="section-label">
                        {cat}
                        {#if cat === 'Charts'}
                            <button
                                class="merge-btn"
                                class:merge-active={mergeActive}
                                onclick={() => (showMergePopover = !showMergePopover)}
                            >{mergeActive ? 'SPLIT' : 'MERGE'}</button>
                        {/if}
                    </div>
                    {#if cat === 'Charts' && showMergePopover}
                        <div class="merge-popover">
                            <span class="merge-popover-title">SELECT CHARTS</span>
                            {#each catTiles as tile}
                                <label class="merge-row">
                                    <input
                                        type="checkbox"
                                        checked={mergeSelection.includes(tile.id)}
                                        onchange={() => toggleMergeSelection(tile.id)}
                                    />
                                    <span>{tile.label}</span>
                                </label>
                            {/each}
                            <button class="merge-apply-btn" onclick={toggleMerge}>
                                {mergeActive ? '⊡ SPLIT CHARTS' : '⊞ MERGE SELECTED'}
                            </button>
                        </div>
                    {/if}
                    {#each catTiles as tile}
                        <label class="tile-row" class:tile-merged={mergeActive && mergeSelection.includes(tile.id)}>
                            <input type="checkbox" checked={tile.visible} onchange={() => toggleTile(tile)} />
                            <span class="checkmark"></span>
                            <span class="tile-name">{tile.label}</span>
                        </label>
                    {/each}
                </div>
            {/each}

            <!-- RESET BUTTON -->
            <div class="sidebar-footer">
                <button class="reset-btn" onclick={resetLayout}>RESET LAYOUT</button>
            </div>
        </div>
    </aside>

    <!-- ── MAIN AREA ── -->
    <div class="main-area">

        <!-- HEADER -->
        <header class="top-bar">
            <div class="header-left">
                <div class="brand">
                    <span class="brand-arg">ARG</span><span class="brand-num">26</span>
                </div>
                <nav class="nav-tabs">
                    <a href="/" class="nav-tab active">TELEMETRY</a>
                    <a href="/car" class="nav-tab">CAR</a>
                </nav>
            </div>
            <div class="header-center">
                <div class="status-pill {readings.ecuState.length == 0 ? "" : (last(readings.ecuState).value[0] > 5 ? "status-live" : last(readings.ecuState).value[0] <= 4 ? "status-idle" : "status-drive")}">
                    <span class="status-dot"></span>
                    <span class="status-text">{status}</span>
                </div>
            </div>
            <div class="header-right">
                <span class="header-meta">FSAE · CORNELL RACING</span>
            </div>
        </header>

        <!-- GRID AREA with car SVG background -->
        <div class="grid-wrap">

            <!-- FSAE car blueprint background -->
            <div class="car-bg" aria-hidden="true">
                <svg viewBox="0 0 1000 440" xmlns="http://www.w3.org/2000/svg"
                     fill="none" stroke="#e8001d" stroke-linecap="round" stroke-linejoin="round">

                    <!-- FRONT WHEEL -->
                    <circle cx="185" cy="330" r="78" stroke-width="2"/>
                    <circle cx="185" cy="330" r="56" stroke-width="1.5"/>
                    <circle cx="185" cy="330" r="11" stroke-width="1.5"/>
                    <line x1="185" y1="274" x2="185" y2="386" stroke-width="1"/>
                    <line x1="129" y1="330" x2="241" y2="330" stroke-width="1"/>
                    <line x1="146" y1="291" x2="224" y2="369" stroke-width="1"/>
                    <line x1="146" y1="369" x2="224" y2="291" stroke-width="1"/>

                    <!-- REAR WHEEL -->
                    <circle cx="790" cy="330" r="80" stroke-width="2"/>
                    <circle cx="790" cy="330" r="58" stroke-width="1.5"/>
                    <circle cx="790" cy="330" r="11" stroke-width="1.5"/>
                    <line x1="790" y1="270" x2="790" y2="390" stroke-width="1"/>
                    <line x1="730" y1="330" x2="850" y2="330" stroke-width="1"/>
                    <line x1="748" y1="289" x2="832" y2="371" stroke-width="1"/>
                    <line x1="748" y1="371" x2="832" y2="289" stroke-width="1"/>

                    <!-- GROUND -->
                    <line x1="0" y1="412" x2="1000" y2="412" stroke-width="1" stroke-opacity="0.25"/>

                    <!-- FRONT WING -->
                    <rect x="12" y="348" width="11" height="40" rx="2" stroke-width="1.5"/>
                    <line x1="23" y1="354" x2="228" y2="345" stroke-width="2"/>
                    <line x1="23" y1="365" x2="228" y2="357" stroke-width="1.5"/>
                    <line x1="23" y1="374" x2="228" y2="367" stroke-width="1.5"/>
                    <rect x="228" y="344" width="11" height="35" rx="2" stroke-width="1.5"/>

                    <!-- NOSE -->
                    <path d="M 23,348 L 107,305 L 248,290" stroke-width="2.5"/>
                    <path d="M 23,358 L 107,330 L 248,318" stroke-width="2"/>

                    <!-- BODY LOWER FLOOR -->
                    <path d="M 248,318 L 728,318" stroke-width="1.5"/>

                    <!-- BODY UPPER SURFACE -->
                    <path d="M 248,290 C 290,278 320,268 360,255 L 400,244 L 425,234 L 438,222"
                          stroke-width="2.5"/>

                    <!-- COCKPIT INNER -->
                    <path d="M 438,222 L 450,214 L 480,210 L 510,213 L 522,222"
                          stroke-width="1.5"/>

                    <!-- ROLL HOOP -->
                    <path d="M 438,222 L 438,162 L 522,162 L 522,222" stroke-width="2.5"/>
                    <line x1="438" y1="165" x2="522" y2="165" stroke-width="3"/>

                    <!-- HEADREST -->
                    <path d="M 370,255 L 374,232 L 412,227 L 416,248" stroke-width="1.2"/>

                    <!-- ENGINE COVER -->
                    <path d="M 522,222 C 542,226 572,214 618,202 L 668,196 C 700,194 730,204 755,222"
                          stroke-width="2.5"/>

                    <!-- REAR BODY -->
                    <path d="M 755,222 C 775,234 795,258 820,280 L 845,300 L 870,318"
                          stroke-width="2.5"/>

                    <!-- SIDEPOD INLET -->
                    <path d="M 350,260 L 380,250 L 410,244" stroke-width="1.2"/>
                    <path d="M 350,272 L 380,262 L 410,256" stroke-width="1"/>

                    <!-- EXHAUST -->
                    <path d="M 730,218 L 762,210 L 790,206" stroke-width="2"/>
                    <circle cx="793" cy="205" r="5" stroke-width="1.5"/>

                    <!-- REAR WING LEFT ENDPLATE -->
                    <rect x="696" y="166" width="14" height="196" rx="3" stroke-width="1.5"/>
                    <!-- REAR WING RIGHT ENDPLATE -->
                    <rect x="870" y="166" width="14" height="196" rx="3" stroke-width="1.5"/>
                    <!-- MAIN PLANE -->
                    <line x1="710" y1="176" x2="870" y2="176" stroke-width="3"/>
                    <!-- FLAP 1 -->
                    <line x1="710" y1="192" x2="870" y2="192" stroke-width="2"/>
                    <!-- DRS FLAP -->
                    <line x1="710" y1="166" x2="870" y2="166" stroke-width="1.5" stroke-dasharray="5,3"/>
                    <!-- PILLAR -->
                    <line x1="775" y1="248" x2="775" y2="320" stroke-width="2"/>
                    <line x1="758" y1="248" x2="792" y2="248" stroke-width="1.5"/>

                    <!-- SUSPENSION FRONT -->
                    <line x1="185" y1="272" x2="262" y2="276" stroke-width="1.2"/>
                    <line x1="185" y1="295" x2="262" y2="292" stroke-width="1.2"/>
                    <line x1="185" y1="310" x2="262" y2="308" stroke-width="1.2"/>

                    <!-- SUSPENSION REAR -->
                    <line x1="790" y1="272" x2="728" y2="276" stroke-width="1.2"/>
                    <line x1="790" y1="295" x2="728" y2="292" stroke-width="1.2"/>
                    <line x1="790" y1="310" x2="728" y2="308" stroke-width="1.2"/>

                    <!-- INTERNAL FRAME (dashed) -->
                    <line x1="320" y1="268" x2="320" y2="318" stroke-width="1" stroke-dasharray="5,4"/>
                    <line x1="438" y1="230" x2="438" y2="318" stroke-width="1" stroke-dasharray="5,4"/>
                    <line x1="522" y1="228" x2="522" y2="318" stroke-width="1" stroke-dasharray="5,4"/>
                    <line x1="668" y1="200" x2="668" y2="318" stroke-width="1" stroke-dasharray="5,4"/>
                    <line x1="755" y1="224" x2="755" y2="318" stroke-width="1" stroke-dasharray="5,4"/>

                    <!-- ROLL HOOP BRACING -->
                    <line x1="446" y1="170" x2="415" y2="235" stroke-width="1" stroke-dasharray="3,4"/>
                    <line x1="514" y1="170" x2="545" y2="240" stroke-width="1" stroke-dasharray="3,4"/>

                    <!-- TECH ANNOTATION DOTS -->
                    <circle cx="480" cy="165" r="3.5" fill="#e8001d" stroke-width="0"/>
                    <circle cx="668" cy="196" r="2.5" fill="#e8001d" stroke-width="0"/>
                    <circle cx="480" cy="210" r="2" fill="#e8001d" stroke-width="0"/>
                </svg>
            </div>

            <!-- GRIDSTACK -->
            <div id="grid-container" class="grid-stack">
                {#each tiles as tile}
                    <div
                        bind:this={tile.el}
                        class="grid-stack-item"
                        {...({'gs-w': tile.w, 'gs-h': tile.h, 'gs-id': tile.id, 'gs-min-w': tile.minW, 'gs-min-h': tile.minH} as any)}
                        style={tile.visible ? '' : 'display:none'}
                    >
                        <div class="grid-stack-item-content tile-content">
                            {#if tile.id === 'speedometer'}
                                <Speedometer velocity={readings.velocity.length == 0 ? [0,0,0] : last(readings.velocity).value} />
                            {:else if tile.id === 'map'}
                                <!-- <Map position={readings.position} /> -->
                                <BetterMap position={readings.position} />
                            {:else if tile.id === 'speed_chart'}
                                <SpeedChart speeds={readings.velocity} />
                            {:else if tile.id === 'power_chart'}
                                <PowerChart power={readings.power} />
                            {:else if tile.id === 'accel_chart'}
                                <AccelChart acceleration={readings.accel} />
                            {:else if tile.id === 'accel_gauge'}
                                <AccelerationGauge acceleration={readings.accel.length == 0 ? [0,0,0] : last(readings.accel).value} />
                            {:else if tile.id === 'ecu_state'}
                                <EcuState ecu_state={readings.ecuState.length == 0 ? -1 : last(readings.ecuState).value[0]} />
                            {:else if tile.id === 'bms_fault'}
                                <BmsFault bms_fault={readings.BMSFaultCode.length == 0 ? 0 : last(readings.BMSFaultCode).value[0]} />
                            {:else if tile.id === 'cells'}
                                <Cells
                                    cell_voltages={readings.cellVoltages.length == 0 ? [0,0] : last(readings.cellVoltages).value}
                                    max_cell_temp={readings.maxCellTemp.length == 0 ? 0 : last(readings.maxCellTemp).value[0]}
                                />
                            {:else if tile.id === 'pack_voltage'}
                                <PackVoltage pack_voltage={readings.packVoltage.length == 0 ? 0 : last(readings.packVoltage).value[0]} />
                            {:else if tile.id === 'wheel_data'}
                                <WheelData
                                    fl_wheel_torque={getLastSingular(readings.fl_torque_request)}
                                    fr_wheel_torque={getLastSingular(readings.fr_torque_request)}
                                    rl_wheel_torque={getLastSingular(readings.rl_torque_request)}
                                    rr_wheel_torque={getLastSingular(readings.rr_torque_request)}
                                    fl_wheel_rpm={getLastSingular(readings.fl_rpm)}
                                    fr_wheel_rpm={getLastSingular(readings.fr_rpm)}
                                    rl_wheel_rpm={getLastSingular(readings.rl_rpm)}
                                    rr_wheel_rpm={getLastSingular(readings.rr_rpm)}
                                />
                            {:else if tile.id === 'motor_temps'}
                                <FourCornerTemps
                                    title="Motor Temps"
                                    fr={readings.fr_motor_temp}
                                    fl={readings.fl_motor_temp}
                                    rr={readings.rr_motor_temp}
                                    rl={readings.rl_motor_temp}
                                    warnTemp={80}
                                    critTemp={110}
                                />
                            {:else if tile.id === 'inv_cp_temps'}
                                <FourCornerTemps
                                    title="Inverter Coldplate"
                                    fr={readings.fr_inv_temp}
                                    fl={readings.fl_inv_temp}
                                    rr={readings.rr_inv_temp}
                                    rl={readings.rl_inv_temp}
                                    warnTemp={60}
                                    critTemp={85}
                                />
                            {:else if tile.id === 'inv_igbt_temps'}
                                <FourCornerTemps
                                    title="Inverter IGBT"
                                    fr={readings.fr_igbt_temp}
                                    fl={readings.fl_igbt_temp}
                                    rr={readings.rr_igbt_temp}
                                    rl={readings.rl_igbt_temp}
                                    warnTemp={100}
                                    critTemp={150}
                                />
                            {:else if tile.id === 'current'}
                                <CurrentSensor
                                    current={readings.tractive_current}
                                    sensorTemp={readings.current_sensor_temp}
                                />
                            {:else if tile.id === 'merged_chart'}
                                {#if mergeActive}
                                    <MergedChart panels={mergePanels} />
                                {/if}
                            {/if}
                        </div>
                    </div>
                {/each}
            </div>
        </div>
    </div>
</div>

<style>
/* ── Layout ─────────────────────────────────────────────────────────── */
.layout {
    display: flex;
    height: 100vh;
    width: 100vw;
    overflow: hidden;
    background: #060608;
}

/* ── Sidebar ─────────────────────────────────────────────────────────── */
.sidebar {
    flex-shrink: 0;
    width: 40px;
    display: flex;
    flex-direction: column;
    background: rgba(10, 10, 14, 0.85);
    backdrop-filter: blur(12px);
    border-right: 1px solid rgba(255,255,255,0.07);
    transition: width 0.25s cubic-bezier(0.4, 0, 0.2, 1);
    overflow: hidden;
    position: relative;
    z-index: 20;
}

.layout.sidebar-open .sidebar { width: var(--sidebar-width, 252px); }

.sidebar-toggle {
    flex-shrink: 0;
    width: 40px;
    height: 40px;
    background: transparent;
    border: none;
    border-bottom: 1px solid rgba(255,255,255,0.07);
    color: #e8001d;
    cursor: pointer;
    display: flex;
    align-items: center;
    justify-content: center;
    transition: background 0.15s;
    align-self: flex-end;
}
.layout.sidebar-open .sidebar-toggle { align-self: stretch; }
.sidebar-toggle:hover { background: rgba(232, 0, 29, 0.08); }
.toggle-arrow { font-size: 10px; pointer-events: none; }

.sidebar-body {
    flex: 1;
    display: flex;
    flex-direction: column;
    overflow-y: auto;
    overflow-x: hidden;
    opacity: 0;
    pointer-events: none;
    transition: opacity 0.2s ease 0s;
    min-width: var(--sidebar-width, 252px);
    scrollbar-width: thin;
    scrollbar-color: rgba(255,255,255,0.1) transparent;
}
.layout.sidebar-open .sidebar-body {
    opacity: 1;
    pointer-events: auto;
    transition: opacity 0.2s ease 0.1s;
}

.sidebar-header {
    padding: 20px 20px 14px;
    border-bottom: 1px solid rgba(255,255,255,0.07);
    margin-bottom: 6px;
    flex-shrink: 0;
}

.sidebar-title {
    font-family: 'Rajdhani', monospace;
    font-size: 24px;
    font-weight: 700;
    letter-spacing: 5px;
    text-transform: uppercase;
    color: #e8001d;
    line-height: 1.25;
    display: block;
}

.sidebar-section { padding: 0 12px 14px; flex-shrink: 0; }

.section-label {
    font-family: 'Rajdhani', monospace;
    font-size: 15px;
    font-weight: 700;
    letter-spacing: 3px;
    text-transform: uppercase;
    color: #d0d0e0;
    padding: 12px 8px 6px;
    border-top: 1px solid rgba(255,255,255,0.07);
    margin-top: 4px;
    display: flex;
    align-items: center;
    justify-content: space-between;
}

.merge-btn {
    font-family: 'Rajdhani', monospace;
    font-size: 13px;
    font-weight: 700;
    letter-spacing: 2px;
    padding: 4px 10px;
    background: rgba(232, 0, 29, 0.08);
    border: 1px solid rgba(232, 0, 29, 0.35);
    color: #e8001d;
    border-radius: 4px;
    cursor: pointer;
    transition: background 0.15s;
    flex-shrink: 0;
}
.merge-btn:hover, .merge-btn.merge-active {
    background: rgba(232, 0, 29, 0.22);
    border-color: #e8001d;
}

.merge-popover {
    background: rgba(8, 8, 14, 0.96);
    border: 1px solid rgba(255,255,255,0.1);
    border-radius: 8px;
    padding: 12px 14px;
    margin: 2px 0 6px;
    display: flex;
    flex-direction: column;
    gap: 8px;
}
.merge-popover-title {
    font-family: 'Share Tech Mono', monospace;
    font-size: 11px;
    letter-spacing: 2px;
    color: #9898b0;
    margin-bottom: 2px;
}
.merge-row {
    display: flex;
    align-items: center;
    gap: 8px;
    font-family: 'Rajdhani', monospace;
    font-size: 16px;
    font-weight: 500;
    color: #c0c0d0;
    cursor: pointer;
}
.merge-row input { cursor: pointer; accent-color: #e8001d; width: 14px; height: 14px; }
.merge-apply-btn {
    margin-top: 4px;
    padding: 9px 0;
    background: rgba(232, 0, 29, 0.12);
    border: 1px solid rgba(232, 0, 29, 0.4);
    color: #e8001d;
    font-family: 'Rajdhani', monospace;
    font-size: 15px;
    font-weight: 700;
    letter-spacing: 2px;
    border-radius: 6px;
    cursor: pointer;
    transition: background 0.15s;
    width: 100%;
}
.merge-apply-btn:hover { background: rgba(232, 0, 29, 0.28); }

.tile-merged .tile-name { color: #555568; }
.tile-merged { opacity: 0.5; pointer-events: none; }

.tile-row {
    display: flex;
    align-items: center;
    gap: 10px;
    padding: 6px 8px;
    cursor: pointer;
    border-radius: 8px;
    transition: background 0.12s;
}
.tile-row:hover { background: rgba(255,255,255,0.06); }
.tile-row input[type='checkbox'] { display: none; }

.checkmark {
    flex-shrink: 0;
    width: 14px;
    height: 14px;
    border: 1px solid rgba(255,255,255,0.2);
    border-radius: 3px;
    position: relative;
    transition: border-color 0.15s, background 0.15s;
}
.tile-row input:checked ~ .checkmark {
    border-color: #e8001d;
    background: rgba(232, 0, 29, 0.18);
}
.tile-row input:checked ~ .checkmark::after {
    content: '✕';
    position: absolute;
    top: -3px; left: 1px;
    font-size: 11px;
    color: #e8001d;
    font-family: monospace;
    line-height: 1;
}

.tile-name {
    font-family: 'Rajdhani', monospace;
    font-size: 15px;
    font-weight: 500;
    color: #888899;
    transition: color 0.15s;
    white-space: nowrap;
}
.tile-row:hover .tile-name { color: #f0f0f4; }
.tile-row:has(input:checked) .tile-name { color: #f0f0f4; }

/* RESET BUTTON */
.sidebar-footer {
    margin-top: auto;
    padding: 16px 16px 20px;
    border-top: 1px solid rgba(255,255,255,0.07);
    flex-shrink: 0;
}

.reset-btn {
    width: 100%;
    padding: 10px 0;
    background: rgba(232, 0, 29, 0.10);
    border: 1px solid rgba(232, 0, 29, 0.35);
    border-radius: 8px;
    color: #e8001d;
    font-family: 'Rajdhani', monospace;
    font-size: 14px;
    font-weight: 700;
    letter-spacing: 3px;
    text-transform: uppercase;
    cursor: pointer;
    transition: background 0.15s, border-color 0.15s;
}
.reset-btn:hover {
    background: rgba(232, 0, 29, 0.20);
    border-color: #e8001d;
}

/* ── Header ──────────────────────────────────────────────────────────── */
.main-area {
    flex: 1;
    display: flex;
    flex-direction: column;
    overflow: hidden;
    min-width: 0;
}

.top-bar {
    flex-shrink: 0;
    height: var(--header-height, 52px);
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding: 0 24px;
    background: rgba(4, 4, 6, 0.90);
    backdrop-filter: blur(12px);
    border-bottom: 1px solid rgba(255,255,255,0.07);
    position: relative;
    z-index: 10;
}

.top-bar::before {
    content: '';
    position: absolute;
    top: 0; left: 0; right: 0;
    height: 2px;
    background: linear-gradient(90deg, #e8001d 0%, transparent 55%);
}

.header-left { display: flex; align-items: center; gap: 20px; }

.brand { display: flex; align-items: baseline; }

.brand-arg {
    font-family: 'Rajdhani', monospace;
    font-size: 24px;
    font-weight: 700;
    color: #f0f0f4;
    letter-spacing: 2px;
}
.brand-num {
    font-family: 'Rajdhani', monospace;
    font-size: 24px;
    font-weight: 700;
    color: #e8001d;
}

.nav-tabs { display: flex; align-items: stretch; gap: 2px; height: var(--header-height, 52px); }

.nav-tab {
    display: flex;
    align-items: center;
    padding: 0 18px;
    font-family: 'Rajdhani', monospace;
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
.nav-tab.active { color: #ffffff; border-bottom: 2px solid #e8001d; }

.header-center {
    position: absolute;
    left: 50%;
    transform: translateX(-50%);
}

.status-pill {
    display: flex;
    align-items: center;
    gap: 8px;
    padding: 5px 14px;
    border: 1px solid rgba(255,255,255,0.10);
    border-radius: 20px;
    background: rgba(255,255,255,0.04);
}
.status-dot {
    width: 7px; height: 7px;
    border-radius: 50%;
    background: #444458;
    flex-shrink: 0;
    transition: background 0.3s, box-shadow 0.3s;
}
/* LIVE — red, radio connected, HV off */
.status-live .status-dot {
    background: #e8001d;
    box-shadow: 0 0 8px rgba(232, 0, 29, 0.7);
    animation: pulse-dot 1.4s ease-in-out infinite;
}
/* IDLE — yellow, car on but stationary */
.status-idle .status-dot {
    background: #f5c400;
    box-shadow: 0 0 8px rgba(245, 196, 0, 0.6);
    animation: pulse-dot-yellow 1.8s ease-in-out infinite;
}
/* DRIVE — green, car moving */
.status-drive .status-dot {
    background: #00d46a;
    box-shadow: 0 0 8px rgba(0, 212, 106, 0.6);
    animation: pulse-dot-green 1.2s ease-in-out infinite;
}
@keyframes pulse-dot {
    0%, 100% { box-shadow: 0 0 4px rgba(232, 0, 29, 0.5); }
    50%       { box-shadow: 0 0 14px rgba(232, 0, 29, 0.9); }
}
@keyframes pulse-dot-yellow {
    0%, 100% { box-shadow: 0 0 4px rgba(245, 196, 0, 0.4); }
    50%       { box-shadow: 0 0 12px rgba(245, 196, 0, 0.8); }
}
@keyframes pulse-dot-green {
    0%, 100% { box-shadow: 0 0 4px rgba(0, 212, 106, 0.4); }
    50%       { box-shadow: 0 0 12px rgba(0, 212, 106, 0.8); }
}
.status-text {
    font-family: 'Rajdhani', monospace;
    font-size: 14px;
    font-weight: 700;
    letter-spacing: 3px;
    color: #888899;
    transition: color 0.3s;
}
.status-live  .status-text { color: #e8001d; }
.status-idle  .status-text { color: #f5c400; }
.status-drive .status-text { color: #00d46a; }

.header-right { display: flex; align-items: center; }
.header-meta {
    font-family: 'Rajdhani', monospace;
    font-size: 14px;
    font-weight: 700;
    letter-spacing: 3px;
    color: #aaaabc;
    text-transform: uppercase;
}

/* ── Grid area ───────────────────────────────────────────────────────── */
.grid-wrap {
    flex: 1;
    overflow-y: auto;
    overflow-x: hidden;
    padding: 12px;
    position: relative;
    scrollbar-width: thin;
    scrollbar-color: rgba(255,255,255,0.08) transparent;
}

/* Car blueprint background */
.car-bg {
    position: absolute;
    inset: 0;
    display: flex;
    align-items: center;
    justify-content: center;
    pointer-events: none;
    z-index: 0;
    opacity: 0.18;
}
.car-bg svg {
    width: 90%;
    max-width: 1100px;
    height: auto;
}

/* ── GridStack overrides ─────────────────────────────────────────────── */
:global(.grid-stack) {
    background: transparent !important;
    position: relative;
    z-index: 1;
}

/* Make item-content fill tile with inset padding */
:global(.grid-stack > .grid-stack-item > .grid-stack-item-content) {
    inset: 6px;
    overflow: hidden;
    border-radius: 18px;
}


/* placeholder */
:global(.grid-stack-placeholder > .placeholder-content) {
    background: rgba(255, 255, 255, 0.03);
    border: 1px dashed rgba(255, 255, 255, 0.12);
    border-radius: 18px;
    inset: 6px;
}

/* ── Resize handle — SE corner only, hidden until hover ─────────── */
:global(.ui-resizable-se) {
    position: absolute !important;
    width: 22px !important;
    height: 22px !important;
    bottom: 8px !important;
    right: 8px !important;
    z-index: 50;
    opacity: 0;
    transition: opacity 0.2s;
    cursor: se-resize;
    background: none !important;
    border: none !important;
}
:global(.grid-stack-item:hover .ui-resizable-se) { opacity: 1; }

/* Red right-triangle that fills the bottom-right corner at 45° */
:global(.ui-resizable-se::before) {
    content: '';
    position: absolute;
    inset: 0;
    background: #e8001d;
    clip-path: polygon(100% 0%, 100% 100%, 0% 100%);
    filter: drop-shadow(0 0 4px rgba(232, 0, 29, 0.55));
    opacity: 0.88;
}
:global(.ui-resizable-se::after) { display: none; }

/* Dragging */
:global(.grid-stack > .grid-stack-item.ui-draggable-dragging) {
    opacity: 0.80;
    z-index: 100;
    box-shadow: 0 20px 60px rgba(0,0,0,0.7);
}
:global(.grid-stack > .grid-stack-item.ui-resizable-resizing) {
    z-index: 100;
}
</style>
