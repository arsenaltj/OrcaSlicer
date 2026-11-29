import shutil
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import qa


class CatalogTests(unittest.TestCase):
    def setUp(self):
        area = TemporaryDirectory()
        self.addCleanup(area.cleanup)
        self.catalog = Path(area.name) / "gui"
        for name in ("case.schema.json", "operations.json", "fixtures.json", "cases"):
            source = qa.HERE / name
            if source.is_dir():
                shutil.copytree(source, self.catalog / name)
            else:
                self.catalog.mkdir(exist_ok=True)
                shutil.copyfile(source, self.catalog / name)

    def test_duplicate_id_across_business_directories_is_rejected(self):
        first = self.catalog / "cases/creation/CRE-MODE-SWITCH-EXIT.json"
        shutil.copyfile(first, first.parents[1] / "slicing" / first.name)
        with self.assertRaisesRegex(ValueError, "Duplicate case ID"):
            qa.load_catalog(self.catalog)

    def test_case_unknown_action_is_rejected(self):
        path = self.catalog / "cases/workbench/WB-HISTORY-HANDOFF.json"
        case = qa.load_json(path)
        case["steps"][0]["action"] = "workbench.missing"
        qa.write_json(path, case)
        with self.assertRaisesRegex(ValueError, "unknown action or assertion"):
            qa.load_catalog(self.catalog)

    def test_case_requires_at_least_one_assertion(self):
        path = self.catalog / "cases/workbench/WB-HISTORY-HANDOFF.json"
        case = qa.load_json(path)
        case["steps"][0]["expect"] = []
        qa.write_json(path, case)
        with self.assertRaisesRegex(ValueError, r"\.steps\[0\]\.expect"):
            qa.load_catalog(self.catalog)

    def test_shared_assertion_edit_changes_only_consuming_case_identity(self):
        before = qa.load_catalog(self.catalog)
        path = self.catalog / "operations.json"
        operations = qa.load_json(path)
        operations["assertions"]["workbench.active_model_matches_fixture"] += "。"
        qa.write_json(path, operations)
        after = qa.load_catalog(self.catalog)
        changed = [key for key in before if before[key]["definition_sha256"] != after[key]["definition_sha256"]]
        self.assertEqual(changed, ["WB-HISTORY-HANDOFF"])


class ReportTests(unittest.TestCase):
    def setUp(self):
        temporary = TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.directory = Path(temporary.name) / "run"
        self.case_id = "WB-HISTORY-HANDOFF"
        self.cases = {self.case_id: qa.load_catalog()[self.case_id]}
        self.runtime = {"version": "trial", "source_commit": "test-source", "source_identity": "test-tree",
                        "exe_sha256": "executable", "runtime_sha256": "runtime"}

    def results(self, steps, *, sample="0" * 64, finding=None):
        case = {"fixture_sha256": sample, "steps": steps}
        if finding:
            case["finding"] = finding
        qa.write_json(self.directory / "results.json", {self.case_id: case})

    def test_build_failure_still_produces_unexecuted_html(self):
        qa.prepare(self.directory, self.cases, None, "Build failed <detail>")
        self.assertEqual(qa.report(self.directory), {"not_run": 1})
        self.assertIn("Build failed &lt;detail&gt;", (self.directory / "index.html").read_text(encoding="utf-8"))

    def test_blocked_case_lists_issue_and_leaves_later_steps_unexecuted(self):
        qa.prepare(self.directory, self.cases, None)
        self.results([dict(status="blocked", actual="Missing QA fixture")], sample="")
        self.assertEqual(qa.report(self.directory), {"blocked": 1})
        report = (self.directory / "index.html").read_text(encoding="utf-8")
        self.assertIn("Missing QA fixture", report)
        self.assertIn('class="not_run"', report)

    def test_pass_requires_verified_runtime_attachment_and_all_steps(self):
        passed = dict(status="passed", actual="Observed target model", evidence=["capture.log"])
        qa.prepare(self.directory, self.cases, None)
        (self.directory / "capture.log").write_text("test evidence", encoding="utf-8")
        self.results([passed])
        with self.assertRaisesRegex(ValueError, "need runtime, sample hash and evidence"):
            qa.report(self.directory)
        run_path = self.directory / "run.json"
        run = qa.load_json(run_path)
        run["runtime"] = self.runtime
        qa.write_json(run_path, run)
        self.assertEqual(qa.report(self.directory), {"not_run": 1})
        self.results([passed] * len(self.cases[self.case_id]["steps"]))
        self.assertEqual(qa.report(self.directory), {"passed": 1})

    def test_evidence_outside_run_is_rejected(self):
        qa.prepare(self.directory, self.cases, self.runtime)
        (self.directory.parent / "capture.log").write_text("outside", encoding="utf-8")
        self.results([dict(status="failed", actual="Unexpected model", evidence=["../capture.log"])])
        with self.assertRaisesRegex(ValueError, "Expected a relative file path"):
            qa.report(self.directory)

    def test_does_not_label_a_failure_as_regression_with_a_different_fixture(self):
        case = self.cases[self.case_id]
        now = dict(fixture_sha256="1" * 64, steps=[dict(status="failed")])
        baseline = dict(fixture_sha256="0" * 64, steps=[dict(status="passed")] * len(case["steps"]))
        self.assertEqual(qa.change_label(case, now, case, baseline), "样本变更")
        now["fixture_sha256"] = "0" * 64
        self.assertEqual(qa.change_label(case, now, case, baseline), "相对基线新增失败")

    def test_preflight_failure_is_nonzero_but_keeps_the_report(self):
        with patch.object(qa, "verify_runtime", side_effect=ValueError("stale runtime")), patch(
                "sys.argv", ["qa.py", "prepare", str(self.directory), "--verify-runtime"]):
            self.assertEqual(qa.main(), 1)
        self.assertIsNone(qa.load_json(self.directory / "run.json")["runtime"])
        self.assertIn("stale runtime", (self.directory / "index.html").read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
