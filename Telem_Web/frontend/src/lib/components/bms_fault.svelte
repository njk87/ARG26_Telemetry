<script lang="ts">
    let {bms_fault}: {bms_fault: number} = $props()

    let state_name = $derived.by(() => {
        let name = ""
        switch (bms_fault) {
            case 0:
                name = "No Fault"
                break;
            case 1:
                name = "Under Voltage"
                break;
            case 2:
                name = "Over Voltage"
                break;
            case 3:
                name = "Under Temperature"
                break;
            case 4:
                name = "Over Temperature"
                break;
            case 5:
                name = "Open Wire"
                break;
            case 6:
                name = "Cell Imbalance"
                break;
            case 7:
                name = "Overcurrent"
                break;
        }
        return name;
    })
</script>

<div class = "card">
    <h2>BMS Fault</h2>
    <p> {state_name} </p>
</div>




<style></style>