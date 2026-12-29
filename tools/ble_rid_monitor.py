#!/usr/bin/env python3
"""Passive BLE OpenDroneID monitor with lightweight message decoding.

The decoder is diagnostic only. It is not a compliance or conformance validator.
"""

import argparse
import asyncio
import csv
import json
from datetime import datetime, timezone
from pathlib import Path
from typing import Optional

from bleak import BleakScanner
from odid_decode import decode_message

ODID_SERVICE_UUID_PREFIX = "0000fffa"
ODID_MARKER = 0x0D


def find_odid_payload(service_data):
    for uuid, value in service_data.items():
        normalized = str(uuid).lower().replace("-", "")
        if normalized != "fffa" and not normalized.startswith(ODID_SERVICE_UUID_PREFIX):
            continue
        data = bytes(value)
        # Service Data value: OpenDroneID marker, message counter, 25-byte message.
        if len(data) == 27 and data[0] == ODID_MARKER:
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
            "header_byte", "interval_seconds", "message_hex", "decoded_json"
        ])

    def on_advertisement(device, advertisement):
        if wanted and device.address.upper() != wanted:
            return

        parsed = find_odid_payload(advertisement.service_data)
        if parsed is None:
            return

        counter, message = parsed
        try:
            decoded = decode_message(message)
        except ValueError:
            return

        now = asyncio.get_running_loop().time()
        header = message[0]
        key = (device.address, header)
        interval = now - last_seen[key] if key in last_seen else None
        last_seen[key] = now

        timestamp = datetime.now(timezone.utc).isoformat(timespec="milliseconds")
        interval_text = f"{interval:.3f}s" if interval is not None else "first"
        rssi = advertisement.rssi
        decoded_json = json.dumps(decoded, ensure_ascii=True, separators=(",", ":"))
        print(
            f"{timestamp}  {device.address}  RSSI={rssi:>4} dBm  "
            f"counter={counter:3d}  {decoded_json}  "
            f"interval={interval_text}  raw={message.hex()}",
            flush=True,
        )

        if writer:
            writer.writerow([
                timestamp, device.address, rssi, counter,
                f"0x{header:02X}",
                f"{interval:.6f}" if interval is not None else "",
                message.hex(),
                decoded_json,
            ])
            csv_file.flush()

    scanner = BleakScanner(detection_callback=on_advertisement)
    print("BLE scan started. Keep the ESP32-C3 powered and nearby.", flush=True)
    print("OpenDroneID messages are decoded for diagnostics; no compliance check is performed.", flush=True)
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
        description="Capture and diagnostically decode OpenDroneID BLE service-data advertisements."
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
