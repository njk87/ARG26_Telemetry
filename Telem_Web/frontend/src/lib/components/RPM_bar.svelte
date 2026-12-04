<script lang="ts">
  import Card from '$lib/components/card.svelte'

  const { rpm } = $props<{ rpm?: number }>()

  const maxRPM = 12000
  const leds = 15

  const lit = $derived.by(() =>
    Math.floor(((rpm ?? 0) / maxRPM) * leds)
  )
</script>

<Card title="RPM">
  <div class="bar">
    {#each Array(leds) as _, i}
      <span class:active={i < lit}></span>
    {/each}
  </div>
  <div class="value">{rpm ?? '--'} RPM</div>
</Card>

<style>
.bar {
  display: flex;
  gap: 6px;
}

span {
  flex: 1;
  height: 14px;
  border-radius: 4px;
  background: #1f2430;
}

span.active {
  background: linear-gradient(90deg, #ffcc00, #e10600);
}

.value {
  margin-top: 10px;
  font-weight: 600;
}
</style>
