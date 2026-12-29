import unittest
from pathlib import Path


class FirmwareInvariantTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root = Path(__file__).resolve().parents[1]

    def test_fc_gps_raw_int_uses_mavlink_common_xml_offsets(self):
        source = (self.root / "firmware/fc-mavlink/remoteid_fc_mavlink.ino").read_text()
        expected = (
            "memcpy(&gps.unixUsec, p, 8)",
            "memcpy(&gps.lat, p + 8, 4)",
            "memcpy(&gps.lon, p + 12, 4)",
            "memcpy(&gps.altMm, p + 16, 4)",
            "memcpy(&gps.vel, p + 24, 2)",
            "memcpy(&gps.cog, p + 26, 2)",
            "gps.fix = p[28]",
            "gps.sats = p[29]",
            "memcpy(&gps.altEllipsoidMm, p + 30, 4)",
            "gps.altEllipsoidMm != 2147483647L",
            "gpsCoordinatesValid()",
        )
        for field_access in expected:
            with self.subTest(field=field_access):
                self.assertIn(field_access, source)

    def test_ota_keeps_signature_verification_enabled(self):
        source = (self.root / "firmware/common/RemoteIDOta.h").read_text()
        self.assertIn("Update.installSignature(&verifier_)", source)
        self.assertIn("Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)", source)
        self.assertIn("Update.end(true)", source)

    def test_m10_rejects_implausible_altitude_corrections(self):
        source = (self.root / "firmware/m10-standalone/remoteid_m10_standalone.ino").read_text()
        self.assertIn("meters >= -200.0 && meters <= 200.0", source)
        self.assertIn("parseGeoidField(geoidGL, meters)", source)
        self.assertIn("mslAltitude >= -1000.0 && mslAltitude <= 100000.0", source)

    def test_identity_placeholders_remain_empty(self):
        for relative in (
            "firmware/fc-mavlink/remoteid_fc_mavlink.ino",
            "firmware/m10-standalone/remoteid_m10_standalone.ino",
        ):
            source = (self.root / relative).read_text()
            self.assertIn('const char OPERATOR_ID[] = "";', source)
            self.assertIn('const char REMOTE_ID_ID[] = "";', source)


if __name__ == "__main__":
    unittest.main()
