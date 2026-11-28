import importlib.util
import pathlib
import unittest
from types import SimpleNamespace
from unittest.mock import patch


PROJECT_ROOT = pathlib.Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location(
    "hil_test_runner", PROJECT_ROOT / "tools" / "hil_test.py"
)
HIL = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(HIL)


class HilRunnerTests(unittest.TestCase):
    def test_chip_identity_preserves_legacy_platform_values(self):
        for chip in ("ESP8266", "ESP32", "ESP32-S3"):
            with self.subTest(chip=chip):
                self.assertEqual(HIL.reported_chip({"platform": chip}), chip)
                self.assertEqual(HIL.reported_chip({"platform": chip, "chip": chip}), chip)
        HIL.check_zone_chip({"platform": "ESP32", "chip": "ESP32-S3"}, "ESP32-S3")
        HIL.check_zone_chip({"platform": "ESP32"}, "ESP32-S3")
        with self.assertRaisesRegex(HIL.HilFailure, "API chip mismatch"):
            HIL.check_zone_chip({"platform": "ESP32", "chip": "ESP32"}, "ESP32-S3")
        with self.assertRaisesRegex(HIL.HilFailure, "inconsistent"):
            HIL.reported_chip({"platform": "ESP8266", "chip": "ESP32-S3"})
        with self.assertRaisesRegex(HIL.HilFailure, "unknown chip"):
            HIL.reported_chip({"platform": "ESP32", "chip": None})

    def test_s3_runner_completes_with_legacy_and_precise_zone_identity(self):
        for chip_field in ({}, {"chip": "ESP32-S3"}):
            with self.subTest(chip_field=chip_field):
                responses = {
                    "/api/hil/status": {
                        "hil": True, "build": "WLEDPIXEL_HIL_TEST", "platform": "ESP32-S3",
                        "wifiConnected": True, "heap": 42000, "displayColumns": 1,
                        "zoneCount": 1, "intensity": 3,
                    },
                    "/api/diagnostics": {"heap": 42000},
                    "/api/zone-settings": {
                        "platform": "ESP32", "zoneNumbers": 1,
                        "mqttDevicePrefix": "wledPixel-test", **chip_field,
                    },
                    "/api/hil/framebuffer": {
                        "rows": 8, "columns": 1, "data": [0], "checksum": HIL.fnv1a([0]),
                    },
                }
                commands = []

                def post(route, params):
                    commands.append(route)
                    if route == "/api/hil/pattern":
                        data = HIL.expected_pattern(params["pattern"], 1)
                        responses["/api/hil/framebuffer"].update(data=data, checksum=HIL.fnv1a(data))
                    return {"accepted": True}

                device = SimpleNamespace(base_url="test device", get=responses.__getitem__, post=post)
                args = SimpleNamespace(
                    host="test", timeout=1, platform="ESP32-S3", requests=0,
                    heap_drift_warning=0, skip_display=False, mqtt_broker=None,
                    pattern_settle=0, pattern_hold_ms=8000, visual_seconds=0,
                )
                with patch.object(HIL, "DeviceApi", return_value=device):
                    HIL.run(args)
                self.assertEqual(commands, ["/api/hil/pattern", "/api/hil/pattern", "/api/hil/release"])

    def test_fnv1a_known_vector(self):
        self.assertEqual(HIL.fnv1a([]), 0x811C9DC5)
        self.assertEqual(HIL.fnv1a(list(b"hello")), 0x4F9F2CAB)

    def test_pattern_generation(self):
        self.assertEqual(HIL.expected_pattern("clear", 3), [0, 0, 0])
        self.assertEqual(HIL.expected_pattern("full", 3), [255, 255, 255])
        self.assertEqual(
            HIL.expected_pattern("checker", 4), [0xAA, 0x55, 0xAA, 0x55]
        )
        self.assertEqual(
            HIL.expected_pattern("diagonal", 10),
            [1, 2, 4, 8, 16, 32, 64, 128, 1, 2],
        )

    def test_framebuffer_validation(self):
        data = [0xAA, 0x55, 0xAA, 0x55]
        frame = {
            "rows": 8,
            "columns": len(data),
            "data": data,
            "checksum": HIL.fnv1a(data),
        }
        self.assertEqual(HIL.validate_framebuffer(frame), data)

        frame["checksum"] ^= 1
        with self.assertRaises(HIL.HilFailure):
            HIL.validate_framebuffer(frame)


if __name__ == "__main__":
    unittest.main()
