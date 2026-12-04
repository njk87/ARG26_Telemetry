<script lang="ts">
    let{fl_wheel_torque, fr_wheel_torque, rl_wheel_torque, rr_wheel_torque, fl_wheel_rpm, fr_wheel_rpm, rl_wheel_rpm, rr_wheel_rpm}: {fl_wheel_torque: number, fr_wheel_torque: number, rl_wheel_torque: number, rr_wheel_torque: number, fl_wheel_rpm: number, fr_wheel_rpm: number, rl_wheel_rpm: number, rr_wheel_rpm: number} = $props()

</script>

<div class="card">
    <h2>Wheel Data</h2>

    <div class="grid-container">
        <div class="grid-item">
            <h4>Front Left Wheel</h4>
            <pre>   {fl_wheel_torque.toFixed(2)} Nm </pre>
            <pre>   {fl_wheel_rpm.toFixed(2)} RPM </pre>
        </div>
        <div class="grid-item">
            <h4> Front Right Wheel</h4>
            <pre>   {fr_wheel_torque.toFixed(2)} Nm </pre>
            <pre>   {fr_wheel_rpm.toFixed(2)} RPM </pre>
        </div>
        <div class="grid-item">
            <h4> Rear Left Wheel</h4>
            <pre>   {rl_wheel_torque.toFixed(2)} Nm </pre>
            <pre>   {rl_wheel_rpm.toFixed(2)} RPM </pre>
        </div>
        <div class="grid-item">
            <h4> Rear Right Wheel</h4>
            <pre>   {rr_wheel_torque.toFixed(2)} Nm </pre>
            <pre>   {rr_wheel_rpm.toFixed(2)} RPM </pre></div>
        </div>
</div>

<style>
    .grid-container {
        display: grid;
        grid-template-columns: 1fr 1fr; /* Defines two equal columns */
        gap: 5px; /* Adds space between items */
    }
    .grid-item {
        text-align: center;
    }
</style>