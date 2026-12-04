<script lang="ts">
    import { onMount } from "svelte";
    import Chart from 'chart.js/auto';
    import type {TelemInfo} from '$lib/types';

    let { telem_data } = $props<{telem_data: TelemInfo[]}>()
    let data = $derived.by(() => {
        if(telem_data == undefined) return []
        return telem_data.filter((val) => val.voltage != undefined)
    });
    let canvas: HTMLCanvasElement;
    let chart = $state<Chart | undefined>(undefined);

    onMount(() => {
        chart = new Chart(canvas, {
            type: 'line',
            data: {
                labels: [1, 2],
                datasets: [{
                    label: 'Battery Voltage (V)',
                    data: [1.1, 1.2],
                    borderColor: '#FFFFFF',
                    pointBackgroundColor: '#ffffff',
                    tension: 0.4,
                    fill: false
                }]
            },
            options: {
                responsive: true,
                aspectRatio: 1,
                animation: {
                    duration: 0 // Disable animations for real-time updates
                },
            }
        });

        return () => {
            if (chart) chart.destroy();
        };
    });

    $effect(() => {
        if(chart && data) {
            let labels = data.map(reading => {
                const date = new Date(reading.timestamp);
                return date.toLocaleTimeString();
            })
            chart.data.labels = labels;
            chart.data.datasets[0].data = data.map(reading => reading.voltage);
            chart.update();
        }
    })
</script>

<div>
    <canvas class="card" bind:this={canvas}></canvas>
</div>

<style>
</style>