import unittest
from tools.odid_decode import decode_message


class DecodeMessageTests(unittest.TestCase):
    def test_basic_id_fields(self):
        message = bytearray(25)
        message[0] = 0x02
        message[1] = 0x12
        message[2:8] = b"RID123"
        decoded = decode_message(message)
        self.assertEqual(decoded["type_name"], "Basic ID")
        self.assertEqual(decoded["id_type"], 1)
        self.assertEqual(decoded["ua_type"], 2)
        self.assertEqual(decoded["uas_id"], "RID123")
        self.assertTrue(decoded["reserved_zero"])

    def test_location_fields(self):
        message = bytearray(25)
        message[0] = 0x12
        message[1] = 0x02
        message[2] = 12
        message[3] = 40
        message[4] = 63  # INV_SPEED_V: signed unknown vertical speed
        message[5:9] = int(52.5e7).to_bytes(4, "little", signed=True)
        message[9:13] = int(13.4e7).to_bytes(4, "little", signed=True)
        message[15:17] = int(1120 * 2).to_bytes(2, "little")
        message[17:19] = int(1025 * 2).to_bytes(2, "little")
        message[21:23] = (12345).to_bytes(2, "little")
        decoded = decode_message(message)
        self.assertEqual(decoded["direction_deg"], 192)
        self.assertEqual(decoded["speed_mps"], 10.0)
        self.assertAlmostEqual(decoded["latitude"], 52.5)
        self.assertAlmostEqual(decoded["longitude"], 13.4)
        self.assertEqual(decoded["altitude_geodetic_m"], 120.0)
        self.assertEqual(decoded["height_m"], 25.0)
        self.assertEqual(decoded["timestamp_seconds_in_hour"], 1234.5)
        self.assertIsNone(decoded["vertical_speed_mps"])  # signed value 63 is the unknown sentinel

    def test_unknown_location_values(self):
        message = bytearray(25)
        message[0] = 0x12
        message[1] = 0x02
        message[2] = 181
        message[3] = 255
        message[13:19] = bytes(6)
        message[21:23] = b"\xff\xff"
        decoded = decode_message(message)
        self.assertIsNone(decoded["direction_deg"])
        self.assertIsNone(decoded["speed_mps"])
        self.assertIsNone(decoded["altitude_baro_m"])
        self.assertIsNone(decoded["timestamp_seconds_in_hour"])

    def test_speed_multiplier_decoding(self):
        message = bytearray(25)
        message[0] = 0x12
        message[1] = 0x01  # high-speed multiplier enabled
        message[3] = 2
        decoded = decode_message(message)
        self.assertEqual(decoded["speed_mps"], 65.25)

    def test_vertical_speed_decoding(self):
        message = bytearray(25)
        message[0] = 0x12
        message[4] = 0xFE  # signed -2, in 0.5 m/s increments
        decoded = decode_message(message)
        self.assertEqual(decoded["vertical_speed_mps"], -1.0)

    def test_system_fields(self):
        message = bytearray(25)
        message[0] = 0x42
        message[1] = 0x05  # fixed operator location, EU classification
        message[10:12] = (2).to_bytes(2, "little")
        message[12] = 15
        message[13:15] = (2200).to_bytes(2, "little")
        message[15:17] = (1800).to_bytes(2, "little")
        message[17] = 0x23
        message[20:24] = (123456).to_bytes(4, "little")
        decoded = decode_message(message)
        self.assertEqual(decoded["operator_location_type"], 1)
        self.assertEqual(decoded["classification_type"], 1)
        self.assertEqual(decoded["area_count"], 2)
        self.assertEqual(decoded["area_radius_m"], 150)
        self.assertEqual(decoded["area_ceiling_m"], 100.0)
        self.assertEqual(decoded["area_floor_m"], -100.0)
        self.assertEqual(decoded["category_eu"], 2)
        self.assertEqual(decoded["class_eu"], 3)
        self.assertEqual(decoded["timestamp_seconds_since_2019"], 123456)

    def test_rejects_wrong_length(self):
        with self.assertRaises(ValueError):
            decode_message(bytes(24))


if __name__ == "__main__":
    unittest.main()
