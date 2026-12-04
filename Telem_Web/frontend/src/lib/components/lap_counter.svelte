<script lang="ts">
  import Card from '$lib/components/card.svelte';
  import { onMount } from 'svelte';

  let lap = $state(1);
  let time = $state(0);

  onMount(() => {
    const i = setInterval(() => time += 10, 10);
    return () => clearInterval(i);
  });

  let formatted = $derived(
    `${String(Math.floor(time / 60000)).padStart(2,'0')}:` +
    `${String(Math.floor(time / 1000) % 60).padStart(2,'0')}.` +
    `${String(time % 1000).padStart(3,'0')}`
  );
  
</script>

<Card title="Lap">
  <div class="lap">
    <strong style="color: white;">Lap {lap}</strong>
    <span style="color: white;">{formatted}</span>
  </div>
</Card>

<style>
.lap {
  display: flex;
  justify-content: space-between;
  font-size: 24px;
}
</style>
