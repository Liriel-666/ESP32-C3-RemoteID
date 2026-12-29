#!/usr/bin/env python3
"""Passive BLE OpenDroneID service-data monitor for ESP32-C3 test captures.

This tool records raw BLE advertisements. It deliberately does not claim
that a packet is standards-compliant or fully decode OpenDroneID fields.
"""

import argparse
import asyncio
import csv
from datetime import datetime, timezone
from pathlib import Path
from typing import Optional

from bleak import BleakScanner

ODID_SERVICE_SUFFIX = "fffa"
ODID_MARKER = 0x0D
MESSAGE_NAMES = {
    0: "Basic ID",
    1: "Location",
    2: "Authentication",
    3: "Self ID",
    4: "System",
    5: "Operator ID",
}


def find_odid_payload(service_data):
    for uuid, value in service_data.items():
        normalized = str(uuid).lower().replace("-", "")
        if not normalized.endswith(ODID_SERVICE_SUFFIX):
            continue
        data = bytes(value)
        # Service Data value: OpenDroneID marker, message counter, 25-byte message.
        if len(data) >= 27 and data[0] == ODID_MARKER:
            return data[1], data[2:27]
    return None


async def run_monitor(seconds: float, address: Optional[str], csv_path: Optional[str]):
    wanted = address.upper() if address else None
    last_seen = {}
    writer = None
    csv_file = None

    if csv_path:
        csv_file = Path(csv_path).open("w", newline="", encoding="utf-8")
        writer = csv.writer(csv_file)
        writer.writerow([
            "timestamp_utc", "address", "rssi_dbm", "counter",
            "header_byte", "interval_seconds", "message_hex"
        ])

    def on_advertisement(device, advertisement):
        if wanted and device.address.upper() != wanted:
            return

        parsed = find_odid_payload(advertisement.service_data)
        if parsed is None:
            return

        counter, message = parsed
        now = asyncio.get_running_loop().time()
        header = message[0]
        key = (device.address, header)
        interval = now - last_seen[key] if key in last_seen else None
        last_seen[key] = now

        timestamp = datetime.now(timezone.utc).isoformat(timespec="milliseconds")
        interval_text = f"{interval:.3f}s" if interval is not None else "first"
        rssi = advertisement.rssi
        print(
            f"{timestamp}  {device.address}  RSSI={rssi:>4} dBm  "
            f"counter={counter:3d}  header=0x{header:02X}  "
            f"interval={interval_text}  data={message.hex()}",
            flush=True,
        )

        if writer:
            writer.writerow([
                timestamp, device.address, rssi, counter,
                f"0x{header:02X}",
                f"{interval:.6f}" if interval is not None else "",
                message.hex(),
            ])
            csv_file.flush()

    scanner = BleakScanner(detection_callback=on_advertisement)
    print("BLE scan started. Keep the ESP32-C3 powered and nearby.", flush=True)
    print("Only raw OpenDroneID service-data frames are recorded.", flush=True)
    try:
        await scanner.start()
        await asyncio.sleep(seconds)
    finally:
        await scanner.stop()
        if csv_file:
            csv_file.close()
        print("BLE scan stopped.", flush=True)


def main():
    parser = argparse.ArgumentParser(
        description="Capture raw OpenDroneID BLE service-data advertisements."
    )
    parser.add_argument("--seconds", type=float, default=60.0,
                        help="capture duration (default: 60)")
    parser.add_argument("--address", help="optional BLE advertiser address filter")
    parser.add_argument("--csv", help="optional CSV output file")
    args = parser.parse_args()

    if args.seconds <= 0:
        parser.error("--seconds must be greater than zero")

    try:
        asyncio.run(run_monitor(args.seconds, args.address, args.csv))
    except KeyboardInterrupt:
        print("\nInterrupted by user.")


if __name__ == "__main__":
    main()
