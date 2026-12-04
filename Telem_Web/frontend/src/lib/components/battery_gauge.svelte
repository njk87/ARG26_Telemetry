<script lang="ts">
    let { voltage, temperature } = $props()
</script>

<div class="card">
  <h2>Battery Voltage</h2>
  <div class="value">{voltage ?? '--'} V</div>
  <div class="sub">Temp {temperature ?? '--'} °C</div>
</div>

<style>
    .value {
        font-size: 36px;
        font-weight: 700;
        color: white;
    }

    h2 {
        margin: 0 0 12px;
        font-size: 13px;
        color: #8b8f98;
        letter-spacing: 1px;
        text-transform: uppercase;
    }

    .sub {
        margin-top: 6px;
        color: #8b8f98;  
    }
</style>
