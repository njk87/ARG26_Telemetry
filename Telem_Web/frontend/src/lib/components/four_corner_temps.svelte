<script lang="ts">
    import type { TelemInfo } from '$lib/types';
    import Chart from 'chart.js/auto';
    import { onMount } from 'svelte';

    let {
        title = 'Temps',
        fr, fl, rr, rl,
        warnTemp = 80,
        critTemp = 110,
    }: {
        title?: string;
        fr: TelemInfo[];
        fl: TelemInfo[];
        rr: TelemInfo[];
        rl: TelemInfo[];
        warnTemp?: number;
        critTemp?: number;
    } = $props();

    let canvas: HTMLCanvasElement;
    let chart = $state<Chart>();

    // Cyan (cold) → green → yellow → orange → red (critical)
    function heatColor(temp: number): string {
        if (temp <= 20) return '#00aaff';
        if (temp >= critTemp) return '#ff2222';
        const t = Math.min(1, Math.max(0, (temp - 20) / (critTemp - 20)));
        return `hsl(${Math.round(200 - t * 200)}, 88%, 55%)`;
    }

    const last = <T,>(arr: T[]) => arr[arr.length - 1];

    let flT = $derived(last(fl).value[0]);
    let frT = $derived(last(fr).value[0]);
    let rlT = $derived(last(rl).value[0]);
    let rrT = $derived(last(rr).value[0]);

    const LINE_COLORS = ['#e8001d', '#4488ff', '#ffaa00', '#00dd88'];
    const CORNERS: [string, () => number][] = [
        ['FL', () => flT],
        ['FR', () => frT],
        ['RL', () => rlT],
        ['RR', () => rrT],
    ];

    onMount(() => {
        chart = new Chart(canvas.getContext('2d')!, {
            type: 'line',
            data: {
                labels: [],
                datasets: ['FL', 'FR', 'RL', 'RR'].map((lbl, i) => ({
                    label: lbl,
                    data: [],
                    borderColor: LINE_COLORS[i],
                    borderWidth: 1.5,
                    pointRadius: 0,
                    tension: 0.35,
                    fill: false,
                })),
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                animation: { duration: 80 },
                plugins: {
                    legend: {
                        display: true,
                        position: 'top',
                        labels: {
                            color: '#888899',
                            font: { family: 'Share Tech Mono', size: 9 },
                            boxWidth: 10,
                            padding: 6,
                        },
                    },
                    tooltip: {
                        backgroundColor: 'rgba(10,10,14,0.88)',
                        borderColor: 'rgba(255,255,255,0.12)',
                        borderWidth: 1,
                        titleColor: '#9898b0',
                        bodyColor: '#f0f0f4',
                        titleFont: { family: 'Share Tech Mono', size: 9 },
                        bodyFont: { family: 'Rajdhani', size: 13, weight: 700 },
                        padding: 8,
                        callbacks: {
                            label: (c) => `  ${c.dataset.label}: ${(c.parsed.y ?? 0).toFixed(1)} °C`,
                        },
                    },
                },
                scales: {
                    x: { display: false },
                    y: {
                        display: true,
                        grid: { color: 'rgba(255,255,255,0.05)' },
                        ticks: {
                            color: '#888899',
                            font: { family: 'Share Tech Mono', size: 9 },
                            maxTicksLimit: 4,
                            callback: (v) => `${v}°`,
                        },
                        border: { color: 'rgba(255,255,255,0.08)' },
                    },
                },
            },
        });
        return () => { if (chart) chart.destroy(); };
    });

    $effect(() => {
        if (!chart) return;
        chart.data.labels = fl.map(x => x.timestamp.toFixed(1));
        chart.data.datasets[0].data = fl.map(x => x.value[0]);
        chart.data.datasets[1].data = fr.map(x => x.value[0]);
        chart.data.datasets[2].data = rl.map(x => x.value[0]);
        chart.data.datasets[3].data = rr.map(x => x.value[0]);
        chart.update('none');
    });
</script>

<div class="card">
    <h2>{title}</h2>

    <div class="heat-grid">
        {#each CORNERS as [pos, getT]}
            {@const t = getT()}
            {@const color = heatColor(t)}
            <div class="heat-cell" class:warn={t >= warnTemp && t < critTemp} class:crit={t >= critTemp}>
                <div class="heat-dot" style="background:{color}; box-shadow:0 0 8px {color}99;"></div>
                <span class="temp-val">{t.toFixed(1)}<span class="deg">°C</span></span>
                <span class="pos-lbl">{pos}</span>
            </div>
        {/each}
    </div>

    <div class="chart-wrap">
        <canvas bind:this={canvas}></canvas>
    </div>
</div>

<style>
.card {
    display: flex;
    flex-direction: column;
    padding: 12px 14px 10px;
    gap: 8px;
    align-items: stretch;
}
.heat-grid {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 5px;
    flex-shrink: 0;
}
.heat-cell {
    display: flex;
    align-items: center;
    gap: 8px;
    padding: 6px 10px;
    background: rgba(255,255,255,0.04);
    border-radius: 8px;
    border: 1px solid transparent;
    transition: border-color 0.3s;
}
.heat-cell.warn { border-color: rgba(255, 170, 0, 0.45); }
.heat-cell.crit {
    border-color: rgba(255, 34, 34, 0.7);
    animation: pulse-crit 1s ease-in-out infinite;
}
@keyframes pulse-crit {
    0%, 100% { border-color: rgba(255, 34, 34, 0.4); }
    50%       { border-color: rgba(255, 34, 34, 1.0); }
}
.heat-dot {
    width: 16px;
    height: 16px;
    border-radius: 50%;
    flex-shrink: 0;
    transition: background 0.4s, box-shadow 0.4s;
}
.temp-val {
    font-family: 'Rajdhani', monospace;
    font-size: 17px;
    font-weight: 700;
    color: #f0f0f4;
    flex: 1;
    line-height: 1;
}
.deg {
    font-size: 11px;
    color: #888899;
    margin-left: 1px;
}
.pos-lbl {
    font-family: 'Share Tech Mono', monospace;
    font-size: 9px;
    letter-spacing: 1.5px;
    color: #888899;
    text-transform: uppercase;
}
.chart-wrap {
    flex: 1;
    min-height: 0;
    position: relative;
}
canvas { width: 100% !important; height: 100% !important; }
</style>
