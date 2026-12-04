<script lang="ts">
    import { cubicInOut } from "svelte/easing";
    import { Tween } from "svelte/motion";

    let {velocity}: {velocity: Array<number>} = $props()

    // The 0 is nessesary or else the reduce function won't square the first element of the array
    // basically doing a magnitude on the vector
    let speed: number = $derived(Math.sqrt(velocity.reduce((accumulator, current) => accumulator + current*current, 0)))
    let tweenedSpeed = new Tween(0, {
        duration: 200, easing: cubicInOut
    })
    $effect(() => {
        tweenedSpeed.target=speed
    })
    const max = 100;
    const ticks = 7;
    let angle = $derived(tweenedSpeed.current/max * Math.PI);
</script>

<div class="card">
    <h2>Speedometer</h2>
    <svg viewBox="0 0 100 80">
        <circle cx=50 cy=80 r=45 class='fg' />
        <line x1=50 y1=80 x2={-50*Math.cos(angle)+50} y2={80-50*Math.sin(angle)} style="stroke:red;stroke-width:2"/>
        {#each {length: ticks-1} as _, i}
            <line 
                x1={-40*Math.cos(i/(ticks-1)*Math.PI)+50} 
                y1={80-40*Math.sin(i/(ticks-1)*Math.PI)} 
                x2={-50*Math.cos(i/(ticks-1)*Math.PI)+50} 
                y2={80-50*Math.sin(i/(ticks-1)*Math.PI)} style="stroke:red;stroke-width:2"
                />
        {/each}
        <line 
            x1={-40*Math.cos(1.0*Math.PI)+50} 
            y1={80-40*Math.sin(1.0*Math.PI)} 
            x2={-50*Math.cos(1.0*Math.PI)+50} 
            y2={80-50*Math.sin(1.0*Math.PI)} style="stroke:red;stroke-width:2"
            />
        <text x="50" y="55">{tweenedSpeed.current.toFixed(1) ?? '--'}</text>
        <text x="50" y="68" class="unit">mph</text>
    </svg> 
    <!-- <input type='range' min=0 max=120 bind:value={speed} /> -->
</div>


<style>
    svg { width: 100%; }
    circle { fill: none; stroke-width: 8; }

    .fg {
        stroke: rgb(196, 40, 40);
        stroke-width: 5px;
    }

    text {
        fill: white;
        font-size: 18px;
        text-anchor: middle;
        font-weight: 700;
    }

    .unit {
        font-size: 8px;
        fill: #8b8f98;
    }

    h2 {
        font-family: 'Rajdhani', monospace;
        color: #9898b0;
        text-transform: uppercase;
        font-size: 13px;
        font-weight: 700;
        letter-spacing: 3px;
    }
</style>