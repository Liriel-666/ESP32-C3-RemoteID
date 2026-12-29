import unittest

from tools.odid_decode import decode_message


class DecodeMessageTests(unittest.TestCase):
    def test_basic_id_fields(self):
        message = bytearray(25)
        message[0] = 0x02
        message[1] = 0x12  # serial number, helicopter/multirotor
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
        message[1] = 0x02  # west flag
        message[2] = 12
        message[3] = 40
        message[5:9] = int(52.5e7).to_bytes(4, "little", signed=True)
        message[9:13] = int(13.4e7).to_bytes(4, "little", signed=True)
        message[15:17] = int((120.0 + 1000.0) * 2).to_bytes(2, "little")
        message[17:19] = int((25.0 + 1000.0) * 2).to_bytes(2, "little")
        message[21:23] = (12345).to_bytes(2, "little")
        decoded = decode_message(message)
        self.assertEqual(decoded["direction_deg"], 192)
        self.assertEqual(decoded["speed_mps"], 10.0)
        self.assertAlmostEqual(decoded["latitude"], 52.5)
        self.assertAlmostEqual(decoded["longitude"], 13.4)
        self.assertEqual(decoded["altitude_geodetic_m"], 120.0)
        self.assertEqual(decoded["height_m"], 25.0)
        self.assertEqual(decoded["timestamp_seconds_in_hour"], 1234.5)

    def test_unknown_location_values(self):
        message = bytearray(25)
        message[0] = 0x12
        message[1] = 0x02  # west flag plus unknown direction encoding
        message[2] = 181
        message[3] = 255
        message[13:19] = b"\\0" * 6
        message[21:23] = b"\\xff\\xff"
        decoded = decode_message(message)
        self.assertIsNone(decoded["direction_deg"])
        self.assertIsNone(decoded["speed_mps"])
        self.assertIsNone(decoded["altitude_baro_m"])
        self.assertIsNone(decoded["timestamp_seconds_in_hour"])

    def test_rejects_wrong_length(self):
        with self.assertRaises(ValueError):
            decode_message(bytes(24))


if __name__ == "__main__":
    unittest.main()
