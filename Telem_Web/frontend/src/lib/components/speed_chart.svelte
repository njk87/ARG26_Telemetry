<script lang="ts">
    import type { TelemInfo } from '$lib/types';
    import Chart from 'chart.js/auto';
    import { onMount } from 'svelte';

    let { speeds }: { speeds: TelemInfo[] } = $props();
    let canvas: HTMLCanvasElement;
    let chart = $state<Chart>();

    onMount(() => {
        const ctx = canvas.getContext('2d')!;

        // Red-to-transparent gradient fill
        const grad = ctx.createLinearGradient(0, 0, 0, 300);
        grad.addColorStop(0,   'rgba(232, 0, 29, 0.55)');
        grad.addColorStop(0.6, 'rgba(232, 0, 29, 0.12)');
        grad.addColorStop(1,   'rgba(232, 0, 29, 0.00)');

        chart = new Chart(canvas, {
            type: 'line',
            data: {
                labels: [],
                datasets: [{
                    label: 'Speed (mph)',
                    data: [],
                    borderColor: '#e8001d',
                    borderWidth: 2,
                    backgroundColor: grad,
                    pointRadius: 0,
                    pointHoverRadius: 4,
                    pointHoverBackgroundColor: '#e8001d',
                    tension: 0.45,
                    fill: true,
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                animation: { duration: 80 },
                interaction: { mode: 'index', intersect: false },
                plugins: {
                    legend: { display: false },
                    tooltip: {
                        backgroundColor: 'rgba(10,10,14,0.85)',
                        borderColor: 'rgba(232,0,29,0.4)',
                        borderWidth: 1,
                        titleColor: '#e8001d',
                        bodyColor: '#f0f0f4',
                        titleFont: { family: 'Share Tech Mono', size: 10 },
                        bodyFont: { family: 'Rajdhani', size: 14, weight: 700 },
                        padding: 10,
                        callbacks: {
                            label: (ctx) => `  ${(ctx.parsed.y ?? 0).toFixed(1)} mph`
                        }
                    }
                },
                scales: {
                    x: {
                        display: true,
                        grid: { color: 'rgba(255,255,255,0.04)' },
                        ticks: {
                            color: '#666677',
                            font: { family: 'Share Tech Mono', size: 9 },
                            maxTicksLimit: 6,
                            maxRotation: 0,
                        },
                        border: { color: 'rgba(255,255,255,0.08)' },
                    },
                    y: {
                        display: true,
                        position: 'left',
                        grid: { color: 'rgba(255,255,255,0.06)' },
                        ticks: {
                            color: '#888899',
                            font: { family: 'Rajdhani', size: 12, weight: 600 },
                            maxTicksLimit: 5,
                            callback: (v) => `${v} m/s`
                        },
                        border: { color: 'rgba(255,255,255,0.08)' },
                    }
                }
            }
        });

        return () => { if (chart) chart.destroy(); };
    });

    $effect(() => {
        if (chart) {
            chart.data.labels = speeds.map(x => x.timestamp.toFixed(1));
            chart.data.datasets[0].data = speeds.map(x =>
                Math.sqrt(x.value.reduce((acc, v) => acc + v * v, 0))
            );
            chart.update('none');
        }
    });
</script>

<div class="card">
    <h2>Speed</h2>
    <div class="chart-wrap">
        <canvas bind:this={canvas}></canvas>
    </div>
</div>

<style>
    .card {
        display: flex;
        flex-direction: column;
        padding: 14px 16px 12px;
        align-items: stretch;
    }
    h2 {
        font-family: 'Rajdhani', monospace;
        font-size: 13px;
        font-weight: 700;
        letter-spacing: 3px;
        text-transform: uppercase;
        color: #9898b0;
        margin-bottom: 8px;
        flex-shrink: 0;
        align-self: flex-start;
    }
    .chart-wrap {
        flex: 1;
        min-height: 0;
        position: relative;
    }
    canvas {
        width: 100% !important;
        height: 100% !important;
    }
</style>
