"""Record numbered ARG26 XBee test messages and show live link statistics."""

import argparse
import csv
from datetime import datetime
import json
import math
from pathlib import Path
import time
import zlib

import serial


RATE_HZ = 10
PAYLOAD_BYTES = 128
FIELDS = ("boot", "seq", "uptime_ms", "rpm", "throttle_pct", "temp_c")


def parse_record(line):
    if len(line) != PAYLOAD_BYTES or line[-18:-10] != b',"crc":"' or line[-2:] != b'"}':
        raise ValueError("invalid record framing")
    digits = line[-10:-2]
    if any(digit not in b"0123456789ABCDEF" for digit in digits):
        raise ValueError("invalid checksum digits")
    checksum = zlib.crc32(line[:-10] + b'00000000"}')
    if checksum != int(digits, 16):
        raise ValueError("checksum mismatch")

    record = json.loads(line)
    if not isinstance(record, dict) or record.get("v") != 2 or any(
        type(record.get(field)) is not int or not 0 <= record[field] <= 0xFFFFFFFF for field in FIELDS
    ):
        raise ValueError("invalid record fields")
    return record


class RecordLines:
    """Carry incomplete lines across UART reads and discard oversized lines."""

    def __init__(self):
        self.pending = b""
        self.discarding = False

    def feed(self, data):
        if self.discarding:
            _, newline, data = data.partition(b"\n")
            if not newline:
                return []
            self.discarding = False

        lines = (self.pending + data).split(b"\n")
        self.pending = lines.pop()
        if len(self.pending) > PAYLOAD_BYTES + 1:
            self.pending = b""
            self.discarding = True
            lines.append(b"oversized record")
        return [line[:-1] if line.endswith(b"\r") else line for line in lines if line]


def display(stats):
    print(
        f"[{stats['elapsed_s']:5.1f}s] {stats['received']} received | "
        f"delivery ~{stats['estimated_delivery_pct']:.1f}% | "
        f"{stats['sequence_gaps']} missing within observed sequences | "
        f"longest gap {stats['longest_gap_s']:.2f}s | "
        f"{stats['invalid_records']} invalid, {stats['duplicates']} duplicate",
        flush=True,
    )


def capture(link, log, seconds):
    writer = csv.writer(log)
    writer.writerow(("elapsed_s", *FIELDS, "result"))
    start = time.monotonic()
    deadline = start + seconds if seconds else math.inf
    last_received = start
    next_report = start + 1
    longest_gap = 0.0
    invalid = duplicates = 0
    seen = {}
    decoder = RecordLines()
    reason = "duration_reached"
    serial_error = None

    def snapshot(now):
        elapsed = now - start
        received = sum(len(sequences) for sequences in seen.values())
        observed_span = sum(max(sequences) - min(sequences) + 1 for sequences in seen.values())
        expected = elapsed * RATE_HZ
        return {
            "elapsed_s": round(elapsed, 3),
            "received": received,
            "nominal_expected": round(expected, 3),
            "estimated_delivery_pct": round(min(100, 100 * received / expected), 3) if expected else 0,
            "sequence_gaps": observed_span - received,
            "longest_gap_s": round(max(longest_gap, now - last_received), 3),
            "invalid_records": invalid,
            "duplicates": duplicates,
        }

    try:
        while time.monotonic() < deadline:
            try:
                data = link.read(min(link.in_waiting or 1, 4096))
            except OSError as error:
                reason = "serial_error"
                serial_error = str(error)
                break

            now = time.monotonic()
            if now >= deadline:
                break
            for line in decoder.feed(data):
                try:
                    record = parse_record(line)
                except ValueError:
                    invalid += 1
                    continue

                sequences = seen.setdefault(record["boot"], set())
                seq = record["seq"]
                result = "duplicate" if seq in sequences else "received"
                if result == "duplicate":
                    duplicates += 1
                else:
                    sequences.add(seq)
                    longest_gap = max(longest_gap, now - last_received)
                    last_received = now
                writer.writerow((f"{now - start:.3f}", *(record[field] for field in FIELDS), result))
            if now >= next_report:
                display(snapshot(now))
                log.flush()
                next_report = now + 1
    except KeyboardInterrupt:
        reason = "user_stopped"

    result = snapshot(min(time.monotonic(), deadline))
    result.update(stop_reason=reason, serial_error=serial_error)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True, help="Receiver port, such as COM7 or /dev/serial0")
    parser.add_argument("--duration", type=float, default=60, help="Seconds to capture (0 until Ctrl+C)")
    parser.add_argument("--distance", type=float, help="Measured antenna separation in metres")
    parser.add_argument("--label", default="", help="Test conditions or notes")
    args = parser.parse_args()
    for name in ("duration", "distance"):
        value = getattr(args, name)
        if value is not None and (not math.isfinite(value) or value < 0):
            parser.error(f"--{name} must be finite and nonnegative")

    link = serial.Serial(port=None, baudrate=115200, timeout=0.1)
    link.dtr = link.rts = False
    link.port = args.port
    try:
        link.open()
    except OSError as error:
        parser.exit(1, f"Could not open {args.port}: {error}\n")

    with link:
        started = datetime.now().astimezone()
        logs = Path(__file__).resolve().parent / "logs"
        logs.mkdir(exist_ok=True)
        stem = logs / f"xbee_10hz_{started:%Y%m%d_%H%M%S_%f}"
        print(f"XBee capture on {args.port} at 115200 baud. Ctrl+C saves a partial run.", flush=True)
        with stem.with_suffix(".csv").open("w", newline="", encoding="utf-8") as log:
            stats = capture(link, log, args.duration)

    metadata = {
        "started": started.isoformat(),
        "port": args.port,
        "distance_m": args.distance,
        "label": args.label,
        "duration_s": args.duration,
        "rate_hz": RATE_HZ,
        "payload_bytes": PAYLOAD_BYTES,
        "statistics": stats,
    }
    stem.with_suffix(".json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    display(stats)
    print(f"Saved {stem}.csv and {stem}.json")
    if stats["serial_error"]:
        print(f"Serial connection interrupted: {stats['serial_error']}")
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
