<script lang="ts">
    let {data} = $props()
</script>

<div class="lights">
    <span class="light ok">ENGINE</span>
    <span class="light">
        BATTERY
    </span>
    <span class="light ok">TPMS</span>
</div>

<style>
    .lights {
        display: flex;
        gap: 12px;
    }

    .light {
        padding: 6px 10px;
        border-radius: 6px;
        font-size: 12px;
        font-weight: 600;
    }

    .ok {
        background: rgba(60,255,111,0.15);
        color: #3cff6f;
    }
</style>
