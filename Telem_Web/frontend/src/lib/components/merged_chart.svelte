<script lang="ts">
    import type { TelemInfo } from '$lib/types';
    import Chart from 'chart.js/auto';
    import { onMount } from 'svelte';

    export type Dataset = {
        label: string;
        color: string;
        data: TelemInfo[];
        valueIndex: number;
    };

    export type Panel = {
        title: string;
        unit: string;
        datasets: Dataset[];
    };

    let { panels }: { panels: Panel[] } = $props();

    // Plain arrays — populated by bind:this inside #each
    let canvasEls: HTMLCanvasElement[] = [];
    let charts: (Chart | undefined)[] = [];

    onMount(() => {
        panels.forEach((panel, i) => {
            const ctx = canvasEls[i]?.getContext('2d');
            if (!ctx) return;
            const isBottom = i === panels.length - 1;

            charts[i] = new Chart(ctx, {
                type: 'line',
                data: {
                    labels: [],
                    datasets: panel.datasets.map(ds => ({
                        label: ds.label,
                        data: [],
                        borderColor: ds.color,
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
                    layout: { padding: { top: 10, bottom: isBottom ? 0 : 4 } },
                    plugins: {
                        legend: { display: false },
                        tooltip: {
                            mode: 'index',
                            intersect: false,
                            backgroundColor: 'rgba(10,10,14,0.88)',
                            borderColor: 'rgba(255,255,255,0.12)',
                            borderWidth: 1,
                            titleColor: '#9898b0',
                            bodyColor: '#f0f0f4',
                            titleFont: { family: 'Share Tech Mono', size: 11 },
                            bodyFont: { family: 'Rajdhani', size: 14, weight: 700 },
                            padding: 6,
                            callbacks: {
                                label: (c) => `  ${c.dataset.label}: ${(c.parsed.y ?? 0).toFixed(2)} ${panel.unit}`,
                            },
                        },
                    },
                    scales: {
                        x: {
                            display: isBottom,
                            grid: { color: 'rgba(255,255,255,0.05)' },
                            ticks: {
                                color: '#888899',
                                font: { family: 'Share Tech Mono', size: 11 },
                                maxTicksLimit: 6,
                            },
                            border: { color: 'rgba(255,255,255,0.08)' },
                        },
                        y: {
                            display: true,
                            title: {
                                display: true,
                                text: `${panel.title} [${panel.unit}]`,
                                color: panel.datasets[0]?.color ?? '#888899',
                                font: { family: 'Share Tech Mono', size: 11 },
                            },
                            grid: { color: 'rgba(255,255,255,0.05)' },
                            ticks: {
                                color: '#888899',
                                font: { family: 'Share Tech Mono', size: 11 },
                                maxTicksLimit: 3,
                            },
                            border: { color: 'rgba(255,255,255,0.08)' },
                        },
                    },
                },
            });
        });

        return () => { charts.forEach(c => c?.destroy()); };
    });

    $effect(() => {
        panels.forEach((panel, i) => {
            const chart = charts[i];
            if (!chart) return;
            const ref = panel.datasets[0]?.data ?? [];
            chart.data.labels = ref.map(x => x.timestamp.toFixed(1));
            panel.datasets.forEach((ds, di) => {
                if (chart.data.datasets[di]) {
                    chart.data.datasets[di].data = ds.data.map(x => x.value[ds.valueIndex] ?? 0);
                }
            });
            chart.update('none');
        });
    });
</script>

<div class="card merged-wrap">
    <div class="panels">
        {#each panels as panel, i}
            <div class="panel" class:panel-last={i === panels.length - 1}>
                <div class="panel-legend-bar">
                    {#each panel.datasets as ds}
                        <span class="legend-item">
                            <span class="legend-swatch" style="background:{ds.color}"></span>
                            <span style="color:{ds.color}">{ds.label}</span>
                            <span class="legend-val" style="color:{ds.color}">
                                {(ds.data.at(-1)?.value[ds.valueIndex] ?? 0).toFixed(1)}
                            </span>
                            <span class="legend-unit">{panel.unit}</span>
                        </span>
                    {/each}
                </div>
                <div class="canvas-wrap">
                    <canvas bind:this={canvasEls[i]}></canvas>
                </div>
            </div>
        {/each}
    </div>
</div>

<style>
.merged-wrap {
    padding: 6px 10px 6px;
    align-items: stretch;
    justify-content: flex-start;
}
.panels {
    display: flex;
    flex-direction: column;
    flex: 1;
    min-height: 0;
    gap: 0;
    width: 100%;
}
.panel {
    flex: 1;
    min-height: 0;
    display: flex;
    flex-direction: column;
    border-bottom: 1px solid rgba(255,255,255,0.06);
}
.panel-last { border-bottom: none; }
.panel-legend-bar {
    display: flex;
    gap: 14px;
    flex-shrink: 0;
    padding: 2px 4px;
    flex-wrap: wrap;
    align-items: center;
}
.legend-item {
    display: flex;
    align-items: center;
    gap: 7px;
    font-family: 'Rajdhani', monospace;
    font-size: 15px;
    font-weight: 600;
    letter-spacing: 1px;
    text-transform: uppercase;
    color: #888899;
}
.legend-swatch {
    width: 16px;
    height: 2px;
    border-radius: 1px;
    flex-shrink: 0;
}
.legend-val {
    font-family: 'Rajdhani', monospace;
    font-size: 22px;
    font-weight: 700;
    line-height: 1;
}
.legend-unit { color: #888899; font-size: 14px; }
.canvas-wrap {
    flex: 1;
    min-height: 0;
    position: relative;
}
canvas { width: 100% !important; height: 100% !important; }
</style>
