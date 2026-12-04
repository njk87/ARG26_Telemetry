<script lang="ts">
    let {ecu_state}: {ecu_state: number} = $props()

    let state_name = $derived.by(() => {
        let name = "";
        switch (ecu_state){
            case -1:
                name = "OFFLINE"
                break
            case 0:
                name = "RESET"
                break;
            case 1:
                name = "INV_READY"
                break;
            case 2:
                name = "TS_ACTIVE"
                break;
            case 3:
                name = "BRAKES_ENGAGED"
                break;
            case 4:
                name = "RTDS"
                break;
            case 5:
                name = "RTD"
                break;
            case 6:
                name = "APPS_FAULT"
                break;
            case 7:
                name = "BRAKE_FAULT"
                break;
            case 8:
                name = "PANIC_STOP"
                break;
            case 9:
                name = "INV_FAULT_DRIVE"
                break;
            case 10:
                name = "INV_FAULT_STATIC"
                break;
        }
        return name;
    })
</script>

<div class = "card">
    <h2>ECU State</h2>
    <p> {state_name} </p>
</div>



<style></style>