<script lang="ts">
  let { acceleration }: {acceleration: Array<number>} = $props();
  let accelMagnitude = $derived(Math.sqrt(acceleration.reduce((accumulator, current) => accumulator + current*current, 0)))

</script>

<section class="card" style="width: auto">
    <h2>Accel (m/s²)</h2>
    <div class="value">
        <div class="elem" style="color: crimson;">
          {acceleration[0] ?? '--'} 
          <div style="border-top: 1px solid gray;">X</div>
        </div>
        <div class="elem" style="color: cornflowerblue;">
          {acceleration[1] ?? '--'} 
          <div style="border-top: 1px solid gray;">Y</div>
        </div>
        <div class="elem" style="color: forestgreen;">
          {acceleration[2] ?? '--'} 
          <div style="border-top: 1px solid gray;">Z</div>
        </div>
    </div>
</section>

<style>
  .value {
    display: grid;
    grid-template-columns: auto auto auto;
    width: max-content;
  }

  .elem {
    /* border: 1px solid gray; */
    padding: 10px;
    padding-left: 1em;
    padding-right: 1em;
    text-align: center;
    width: auto;
    font-size: 20px;
  }
</style>
