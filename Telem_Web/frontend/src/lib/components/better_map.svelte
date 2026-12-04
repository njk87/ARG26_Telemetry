<script lang='ts'>
    import type { TelemInfo } from "$lib/types";
    import { circle, Map, map, polyline, tileLayer } from "leaflet";
    import { onDestroy, onMount, tick } from "svelte";

    let mapElem: HTMLElement;
    let checkForResize: HTMLElement;
    // @ts-ignore
    let {position}: {position: TelemInfo[]} = $props()
    $effect(() => {
        if(position.length == 0) {
            position = [{
                telem_type: "position",
                timestamp: 0,
                value: [42.44354890536735, -76.48229001933313]
            }]
        }
    })
    let zoom = 18;
    let mapReal: Map;
    let resizeObserver: ResizeObserver;
    let resizeTimeoutID: NodeJS.Timeout;

    onMount(async () => {
        await tick();
        mapReal = map(mapElem, {
            // @ts-ignore
            center: position[position.length-1].value,
            zoom: zoom
        });
        // USGS
        // tileLayer("https://basemap.nationalmap.gov/arcgis/rest/services/USGSImageryOnly/MapServer/tile/{z}/{y}/{x}", {
        //     maxZoom: 16,
        //     attribution: '&copy; <a href="https://basemap.nationalmap.gov/">USGS</a>'
        // }).addTo(mapReal);
        // Esri World Imagery (Satellite)
        tileLayer('https://server.arcgisonline.com/ArcGIS/rest/services/World_Imagery/MapServer/tile/{z}/{y}/{x}', {
            maxZoom: 18,
            attribution: '&copy; Esri'
        }).addTo(mapReal);

        // Observe container resize
        resizeObserver = new ResizeObserver(() => {
            clearTimeout(resizeTimeoutID);
            resizeTimeoutID = setTimeout(() => {
                handleResize();
            }, 1000); // Wait 300ms after resize stops
        });
        resizeObserver.observe(checkForResize);

        mapReal.dragging.disable();
        mapReal.touchZoom.disable();
        mapReal.doubleClickZoom.disable();
        mapReal.scrollWheelZoom.disable();
        mapReal.boxZoom.disable();
        mapReal.keyboard.disable();
    })

    $effect(() => {
        if(mapReal && position && position.length > 0) {
            // @ts-ignore
            mapReal.setView(position[position.length-1].value, zoom, {
                animate: true,
                duration: 0.5,
            })

            const coordinates = position.map((p) => p.value)

            // @ts-ignore
            circle(coordinates[coordinates.length-1], {
                color: 'red',
                fillColor: 'red',
                fillOpacity: 0.5,
                radius: 5
            }).addTo(mapReal);


            // Draw line connecting all points
            if (coordinates.length > 1) {
                // @ts-ignore
                polyline(coordinates, {
                    color: 'red',
                    weight: 3,
                    opacity: 0.8
                }).addTo(mapReal);
            }

        }
    })

    onDestroy(() => {
        if(resizeObserver) {
            resizeObserver.disconnect();
        }
        if(mapReal) {
            mapReal.remove()
        }
    })


    function handleResize() {
        if (mapReal) {
            // Get current center before resize
            const center = mapReal.getCenter();
            
            // Invalidate size
            mapReal.invalidateSize(true);

            if(position && position.length > 0) {
                const coordinates = position.map((p) => p.value)

                // @ts-ignore
                circle(coordinates[coordinates.length-1], {
                    color: 'red',
                    fillColor: 'red',
                    fillOpacity: 0.5,
                    radius: 5 // in meters
                }).addTo(mapReal);

                // Draw line connecting all points
                if (coordinates.length > 1) {
                    // @ts-ignore
                    polyline(coordinates, {
                        color: 'red',
                        weight: 3,
                        opacity: 0.8
                    }).addTo(mapReal);
                }
            }
            
            // Pan back to center smoothly
            mapReal.panTo(center, { duration: 0.3 });
        }
    }
</script>

<div class="card" bind:this={checkForResize}>
    <div id="map" bind:this={mapElem}></div>
</div>

<style>
    #map {
        height: 400vh;
        width: 100%;
        box-sizing: border-box;
    }
</style>