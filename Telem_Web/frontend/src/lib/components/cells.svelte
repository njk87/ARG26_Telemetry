<script lang="ts">
    let{cell_voltages, max_cell_temp}: {cell_voltages: number[], max_cell_temp: number} = $props()

</script>

<div class="card">
    <h2>Cell Voltages</h2>

    <h4> Min Voltage</h4>
    <p> {cell_voltages[0]}V </p>
    <h4> Max Voltage</h4>
    <p> {cell_voltages[1]}V </p>

    <h2>Max Cell Temp</h2>
    <p> {max_cell_temp}&deg;C </p>
</div>