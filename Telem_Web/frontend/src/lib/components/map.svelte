<script lang="ts">
    import { BACKEND_ROUTE, type TelemInfo } from "$lib/types";
    import type { MapInfo } from "$lib/types";
    import { onMount } from "svelte";
    import { Tween } from "svelte/motion";

    // Keeping an array of both because it could be used for like a tail effect.
    let {position}: {position: TelemInfo[]} = $props()
    let img_data: MapInfo = $state({
        map_name: "B-lot",
        lattitude_tr_corner: 42.44780,
        lattitude_width: 0.00329,
        longitude_tr_corner: -76.46743,
        longitude_height: -0.00642,
    })
    let img_name = $derived(img_data.map_name)
    onMount(() => {
        function withinBounds(mapInfo: MapInfo, coords: number[]) {
            // Check if in bounds later
            return true
        }
        async function getMapData() {
            const response = await fetch(BACKEND_ROUTE+'/maps');
            const response_data: MapInfo[] = await response.json()
            for(let i = 0; i < response_data.length; i++) {
                if(withinBounds(response_data[i], position[0].value)) {
                    img_data = response_data[i]
                    return;
                }
            }
        }

        getMapData();
    })
    function map_range(lat_corner: number, lat_width: number, lon_corner: number, lon_height: number, width: number, height: number, pos: number[]): number[] {
        return [
            (pos[0]-lat_corner)*width/(lat_width),
            (pos[1]-lon_corner)*height/(lon_height),
        ]
    }
    let width = $state(0), height = $state(0);
    let mapped_positions = $derived( position.map((x) =>  map_range(img_data.lattitude_tr_corner, img_data.lattitude_width, img_data.longitude_tr_corner, img_data.longitude_height, width, height, x.value)))
    let new_pos = $derived(mapped_positions[mapped_positions.length-1])
</script>

<!-- TODO: Use a maps API to display the longitudes/lattitudes -->
<div class="card">
    <span></span>
    <div style="position: relative">
        <div class="point" style="left: {new_pos[0]-5}px; top: {new_pos[1]-5}px"></div>
        <svg style="position: absolute" width={width} height={height}>
            {#each mapped_positions as mapped_pos, i}
            {#if i > 0}
                <line 
                x1="{mapped_positions[i-1][0]}" y1="{mapped_positions[i-1][1]}" 
                x2="{mapped_pos[0]}" y2="{mapped_pos[1]}" 
                stroke="crimson" stroke-width=2 opacity="{i/mapped_pos.length}"
                />
            {/if}
            {/each}
        </svg>
        <img class="map" src={BACKEND_ROUTE+"/maps/{img_name}"} alt="Map of {img_name}" bind:clientWidth={width} bind:clientHeight={height}/>
    </div>
</div>

<style>
    .map {
        width: 100%;
        object-fit: cover;
    }
    .point {
        width: 10px;
        height: 10px;
        border-radius: 100%;
        background-color: crimson;
        position: absolute;
    }
</style>