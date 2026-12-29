"""Small, dependency-free decoder for 25-byte OpenDroneID messages.

This is a diagnostic aid, not a compliance or conformance validator.
"""
from __future__ import annotations

import struct

MESSAGE_NAMES = {
    0: "Basic ID",
    1: "Location",
    2: "Authentication",
    3: "Self ID",
    4: "System",
    5: "Operator ID",
    15: "Message Pack",
}


def _ascii(data: bytes) -> str:
    return data.split(b"\\0", 1)[0].decode("ascii", errors="replace")


def _altitude(raw: int) -> float | None:
    value = raw / 2.0 - 1000.0
    return None if value == -1000.0 else value


def decode_message(message: bytes) -> dict:
    """Decode one packed 25-byte OpenDroneID message into a JSON-safe dict."""
    data = bytes(message)
    if len(data) != 25:
        raise ValueError(f"OpenDroneID message must be 25 bytes, got {len(data)}")

    header = data[0]
    msg_type = header >> 4
    version = header & 0x0F
    result = {
        "type": msg_type,
        "type_name": MESSAGE_NAMES.get(msg_type, "Unknown"),
        "version": version,
    }

    if msg_type == 0:  # Basic ID
        result.update({
            "id_type": data[1] >> 4,
            "ua_type": data[1] & 0x0F,
            "uas_id": _ascii(data[2:22]),
            "reserved_zero": data[22:25] == b"\\0\\0\\0",
        })
    elif msg_type == 1:  # Location/Vector
        flags = data[1]
        direction = data[2] + (180 if flags & 0x02 else 0)
        speed_raw = data[3]
        speed = speed_raw * (0.75 if flags & 0x01 else 0.25)
        lat = struct.unpack_from("<i", data, 5)[0] / 1e7
        lon = struct.unpack_from("<i", data, 9)[0] / 1e7
        baro = _altitude(struct.unpack_from("<H", data, 13)[0])
        geo = _altitude(struct.unpack_from("<H", data, 15)[0])
        height = _altitude(struct.unpack_from("<H", data, 17)[0])
        timestamp_raw = struct.unpack_from("<H", data, 21)[0]
        result.update({
            "status": flags >> 4,
            "height_reference": "AGL" if flags & 0x04 else "takeoff",
            "direction_deg": None if direction == 361 else direction,
            "speed_mps": None if speed_raw == 255 else speed,
            "vertical_speed_raw": struct.unpack_from("<b", data, 4)[0],
            "latitude": None if lat == 0.0 and lon == 0.0 else lat,
            "longitude": None if lat == 0.0 and lon == 0.0 else lon,
            "altitude_baro_m": baro,
            "altitude_geodetic_m": geo,
            "height_m": height,
            "horizontal_accuracy_code": data[19] & 0x0F,
            "vertical_accuracy_code": data[19] >> 4,
            "speed_accuracy_code": data[20] & 0x0F,
            "baro_accuracy_code": data[20] >> 4,
            "timestamp_seconds_in_hour": None if timestamp_raw == 0xFFFF else timestamp_raw / 10.0,
            "timestamp_accuracy_code": data[23] & 0x0F,
        })
    elif msg_type == 4:  # System
        area_count = struct.unpack_from("<H", data, 10)[0]
        timestamp = struct.unpack_from("<I", data, 20)[0]
        result.update({
            "operator_location_type": data[1] & 0x03,
            "classification_type": (data[1] >> 2) & 0x07,
            "operator_latitude": struct.unpack_from("<i", data, 2)[0] / 1e7,
            "operator_longitude": struct.unpack_from("<i", data, 6)[0] / 1e7,
            "area_count": area_count,
            "area_radius_m": data[12] * 10,
            "category_eu": data[17] >> 4,
            "class_eu": data[17] & 0x0F,
            "operator_altitude_geodetic_m": _altitude(struct.unpack_from("<H", data, 18)[0]),
            "timestamp_seconds_since_2019": None if timestamp == 0xFFFFFFFF else timestamp,
        })
    elif msg_type == 5:  # Operator ID
        result.update({
            "operator_id_type": data[1],
            "operator_id": _ascii(data[2:22]),
        })
    elif msg_type == 3:  # Self ID
        result.update({
            "description_type": data[1],
            "description": _ascii(data[2:25]),
        })
    elif msg_type == 2:  # Authentication; raw fields retained for specialist tooling
        result.update({"raw_payload_hex": data[1:].hex()})
    else:
        result.update({"raw_payload_hex": data[1:].hex()})

    return result
