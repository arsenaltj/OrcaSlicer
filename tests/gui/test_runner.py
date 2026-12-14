from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import pilot_actions
import qa
import runner


class FixtureTests(unittest.TestCase):
    def setUp(self):
        area = TemporaryDirectory()
        self.addCleanup(area.cleanup)
        self.base = Path(area.name)
        self.seed = self.base / "seed"
        self.seed.mkdir()
        (self.seed / "profile.conf").write_text("fixture only", encoding="utf-8")
        self.manifest = self.base / "manifest.json"
        self.data = {"schema_version": 1, "fixtures": {"seed-v1": {
            "directory": "seed", "sha256": qa.content_id(runner.fixture_files(self.seed))}}}
        qa.write_json(self.manifest, self.data)

    def test_fixture_copy_preserves_original_and_checks_digest(self):
        target = self.base / "target"
        _fixture, digest = runner.bind_fixture(self.manifest, "seed-v1", target)
        self.assertEqual(digest, self.data["fixtures"]["seed-v1"]["sha256"])
        (target / "profile.conf").write_text("app wrote to its profile", encoding="utf-8")
        self.assertEqual((self.seed / "profile.conf").read_text(encoding="utf-8"), "fixture only")

    def test_changed_fixture_is_blocked_before_launch(self):
        (self.seed / "profile.conf").write_text("unexpected fixture input", encoding="utf-8")
        with self.assertRaises(runner.Blocked):
            runner.bind_fixture(self.manifest, "seed-v1", self.base / "target")
        self.assertFalse((self.base / "target").exists())

    def test_unbound_fixture_is_blocked(self):
        with self.assertRaises(runner.Blocked):
            runner.bind_fixture(self.manifest, "unknown-v1", self.base / "target")

    def test_manifest_cannot_bind_profile_outside_its_root(self):
        self.data["fixtures"]["seed-v1"]["directory"] = "../seed"
        qa.write_json(self.manifest, self.data)
        with self.assertRaises(runner.Blocked):
            runner.bind_fixture(self.manifest, "seed-v1", self.base / "target")


class PilotCaseTests(unittest.TestCase):
    def test_pilot_cases_match_executable_action_and_assertion_sets(self):
        cases = qa.load_catalog()
        supervised = {name for name, case in cases.items() if case.get("execution") == "supervised"}
        self.assertEqual(supervised, {f"WORKSPACE-SLICE-{name}" for name in (
            "DIRECT-GCODE", "EMPTY", "GCODE-PLATES", "GCODE-RETRY", "NAV-DPI", "PRINT-EXPORT", "PROJECT-SAVE")})
        self.assertTrue(all(pilot_actions.supports(case) for name, case in cases.items() if name not in supervised))
        case = cases["CRE-MODE-SWITCH-EXIT"]
        case["steps"][0]["expect"]["workbench.active_model_matches_fixture"] = "unexpected extra assertion"
        self.assertFalse(pilot_actions.supports(case))

    def test_native_gcode_reads_commands_and_real_layer_markers(self):
        with TemporaryDirectory() as area:
            file = Path(area) / "plate.gcode"
            file.write_text("; CHANGE_LAYER\nT0\n; T1\n; CHANGE_LAYER\nT2 ; active tool\n", encoding="utf-8")
            result = pilot_actions.gcode_values(file)
            self.assertEqual(result["layers"], 2)
            self.assertEqual(result["tools"], [0, 2])

    def test_fixture_expectation_change_is_not_a_product_regression(self):
        case = qa.load_catalog()["SLICE-MULTICOLOR-3MF"]
        baseline = {"fixture_sha256": "0" * 64, "fixture_binding_sha256": "1" * 64,
                    "steps": [{"status": "passed"}] * len(case["steps"])}
        current = {**baseline, "fixture_binding_sha256": "2" * 64, "steps": [{"status": "failed"}]}
        self.assertEqual(qa.change_label(case, current, case, baseline), "样本预期变更")

    def test_occupied_port_prevents_launch(self):
        with patch("runner.socket.socket") as socket_type:
            socket_type.return_value.__enter__.return_value.connect_ex.return_value = 0
            with self.assertRaises(runner.Blocked):
                runner.require_local_port()


if __name__ == "__main__":
    unittest.main()
