# ARG26 XBee range test

The Teensy sends a numbered, checksummed 128-byte record every 100 ms over its
existing `Serial2` connection at 115200 baud. It starts automatically and can run
from bench or portable power. The records contain simulated RPM, throttle and
temperature. The capture runs directly in a terminal on the laptop.

## Bench setup

1. Connect an antenna to each XBee. Power the ARG26 transmitter board through its
   verified supply input. Verify the board's power routing before using USB and
   bench power together.
2. Put the receiving XBee on a compatible USB adapter and connect that adapter to
   the laptop. Confirm the two radios are paired and use transparent UART mode
   at 115200 baud. Close other serial tools before starting the capture.
3. Open this folder as a PlatformIO project and build `teensy40-xbee-range`.
   Upload it to the ARG26 Teensy when ready. This replaces the Teensy's installed
   firmware. The production project is in [TELEM_rev1](../TELEM_rev1).
4. With the antennas a few metres apart, run the capture and verify that data
   resumes after power-cycling each radio. Reuse the same setup for timed runs at
   measured distances.

## Run from VS Code

Open the containing `ARG26_Telemetry` folder in VS Code. Choose **Terminal → Run
Task → ARG26 XBee: Record 60 seconds**, then enter the receiver COM port, measured
distance and optional notes. `COM12` is the default for the bench Explorer. If
the radios were paired temporarily, keep both powered between runs.

To run manually from the `XBee_Range` folder in PowerShell, replace `COMx` with
the receiver's port.

```powershell
& 'C:\Users\nolan\.platformio\penv\Scripts\python.exe' .\capture.py --port COMx --duration 60 --distance 5 --label 'Bench baseline'
```

The terminal reports received records, estimated delivery for the full capture,
sequence gaps, and longest silence. Packet CSV and run metadata JSON are saved
under `logs/`. The full-capture delivery estimate uses 10 messages per second as
its denominator, including silence at the beginning and end. Capture edges can
differ by about one record. Ctrl+C saves a partial run.

If the receiving XBee stays in the off-car box, this script can also run on the
Pi with pySerial and `--port /dev/serial0`. Stop the dashboard service while the
capture owns the UART and restart the service when finished.
