<script lang="ts">
    import type { TelemInfo } from '$lib/types';
    import Chart from 'chart.js/auto';
    import { onMount } from 'svelte';

    let {
        current,
        sensorTemp,
        maxCurrent = 400,
        warnCurrent = 250,
        critCurrent = 350,
        warnTemp = 60,
        critTemp = 85,
    }: {
        current: TelemInfo[];
        sensorTemp: TelemInfo[];
        maxCurrent?: number;
        warnCurrent?: number;
        critCurrent?: number;
        warnTemp?: number;
        critTemp?: number;
    } = $props();

    let canvas: HTMLCanvasElement;
    let chart = $state<Chart>();

    const last = <T,>(arr: T[]) => arr[arr.length - 1];

    let curA  = $derived(last(current).value[0]);
    let tempC = $derived(last(sensorTemp).value[0]);

    // Blue (low) → cyan → green → yellow → red (critical)
    function currentColor(a: number): string {
        if (a <= 0) return '#4488ff';
        if (a >= critCurrent) return '#ff2222';
        const t = Math.min(1, Math.max(0, a / critCurrent));
        return `hsl(${Math.round(220 - t * 220)}, 88%, 55%)`;
    }

    function heatColor(temp: number): string {
        if (temp <= 20) return '#00aaff';
        if (temp >= critTemp) return '#ff2222';
        const t = Math.min(1, Math.max(0, (temp - 20) / (critTemp - 20)));
        return `hsl(${Math.round(200 - t * 200)}, 88%, 55%)`;
    }

    let curColor  = $derived(currentColor(curA));
    let tempColor = $derived(heatColor(tempC));

    let pct = $derived(Math.min(1, Math.max(0, curA / maxCurrent)));

    onMount(() => {
        chart = new Chart(canvas.getContext('2d')!, {
            type: 'line',
            data: {
                labels: [],
                datasets: [{
                    label: 'Current',
                    data: [],
                    borderColor: '#4488ff',
                    borderWidth: 1.5,
                    pointRadius: 0,
                    tension: 0.35,
                    fill: true,
                    backgroundColor: 'rgba(68, 136, 255, 0.08)',
                }],
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                animation: { duration: 80 },
                plugins: {
                    legend: { display: false },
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
                            label: (c) => `  Current: ${(c.parsed.y ?? 0).toFixed(1)} A`,
                        },
                    },
                },
                scales: {
                    x: { display: false },
                    y: {
                        display: true,
                        min: 0,
                        grid: { color: 'rgba(255,255,255,0.05)' },
                        ticks: {
                            color: '#888899',
                            font: { family: 'Share Tech Mono', size: 9 },
                            maxTicksLimit: 4,
                            callback: (v) => `${v}A`,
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
        chart.data.labels = current.map(x => x.timestamp.toFixed(1));
        chart.data.datasets[0].data = current.map(x => x.value[0]);
        chart.update('none');
    });
</script>

<div class="card">
    <h2>CURRENT SENSOR</h2>

    <div class="readout-row">
        <div class="current-block" class:warn={curA >= warnCurrent && curA < critCurrent} class:crit={curA >= critCurrent}>
            <span class="current-val" style="color:{curColor}; text-shadow:0 0 12px {curColor}66;">
                {curA.toFixed(1)}<span class="unit">A</span>
            </span>
            <div class="bar-track">
                <div class="bar-fill" style="width:{pct * 100}%; background:{curColor}; box-shadow:0 0 6px {curColor}88;"></div>
            </div>
            <span class="sub-lbl">TRACTIVE CURRENT</span>
        </div>

        <div class="temp-block" class:warn={tempC >= warnTemp && tempC < critTemp} class:crit={tempC >= critTemp}>
            <div class="heat-dot" style="background:{tempColor}; box-shadow:0 0 8px {tempColor}99;"></div>
            <div class="temp-info">
                <span class="temp-val">{tempC.toFixed(1)}<span class="deg">°C</span></span>
                <span class="sub-lbl">SENSOR TEMP</span>
            </div>
        </div>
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
.readout-row {
    display: flex;
    gap: 8px;
    flex-shrink: 0;
}
.current-block {
    flex: 1;
    display: flex;
    flex-direction: column;
    gap: 5px;
    padding: 8px 10px;
    background: rgba(255,255,255,0.04);
    border-radius: 8px;
    border: 1px solid transparent;
    transition: border-color 0.3s;
}
.current-block.warn { border-color: rgba(255, 170, 0, 0.45); }
.current-block.crit {
    border-color: rgba(255, 34, 34, 0.7);
    animation: pulse-crit 1s ease-in-out infinite;
}
.current-val {
    font-family: 'Rajdhani', monospace;
    font-size: 28px;
    font-weight: 700;
    line-height: 1;
    transition: color 0.4s, text-shadow 0.4s;
}
.unit {
    font-size: 14px;
    margin-left: 2px;
    color: #888899;
}
.bar-track {
    width: 100%;
    height: 4px;
    background: rgba(255,255,255,0.08);
    border-radius: 2px;
    overflow: hidden;
}
.bar-fill {
    height: 100%;
    border-radius: 2px;
    transition: width 0.15s, background 0.4s, box-shadow 0.4s;
}
.sub-lbl {
    font-family: 'Share Tech Mono', monospace;
    font-size: 8px;
    letter-spacing: 1.5px;
    color: #888899;
    text-transform: uppercase;
}
.temp-block {
    display: flex;
    align-items: center;
    gap: 8px;
    padding: 8px 10px;
    background: rgba(255,255,255,0.04);
    border-radius: 8px;
    border: 1px solid transparent;
    transition: border-color 0.3s;
    min-width: 100px;
}
.temp-block.warn { border-color: rgba(255, 170, 0, 0.45); }
.temp-block.crit {
    border-color: rgba(255, 34, 34, 0.7);
    animation: pulse-crit 1s ease-in-out infinite;
}
.heat-dot {
    width: 14px;
    height: 14px;
    border-radius: 50%;
    flex-shrink: 0;
    transition: background 0.4s, box-shadow 0.4s;
}
.temp-info {
    display: flex;
    flex-direction: column;
    gap: 2px;
}
.temp-val {
    font-family: 'Rajdhani', monospace;
    font-size: 17px;
    font-weight: 700;
    color: #f0f0f4;
    line-height: 1;
}
.deg {
    font-size: 11px;
    color: #888899;
    margin-left: 1px;
}
@keyframes pulse-crit {
    0%, 100% { border-color: rgba(255, 34, 34, 0.4); }
    50%       { border-color: rgba(255, 34, 34, 1.0); }
}
.chart-wrap {
    flex: 1;
    min-height: 0;
    position: relative;
}
canvas { width: 100% !important; height: 100% !important; }
</style>
