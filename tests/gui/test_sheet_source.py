from copy import deepcopy
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch
from urllib.parse import parse_qs, urlsplit

import feishu_source
import pilot_actions
import qa
import runner
import sheet_source


class SheetSnapshotTests(unittest.TestCase):
    def setUp(self):
        self.operations = qa.load_json(qa.HERE / "operations.json")
        self.sample = "clean-creation-profile-v1"
        self.snapshot = {"schema_version": 1, "source": {"kind": "feishu-browser", "captured_at": "2026-11-29T09:41:25Z"},
                         "sheets": [self.sheet("first", "智能模块", ("TEST-FIRST", "P0", "启用"),
                                               ("TEST-SECOND", "P1", "启用"), ("TEST-HIDDEN", "P0", "停用")),
                                   self.sheet("second", "高级模块", ("TEST-THIRD", "P2", "启用"))]}

    def sheet(self, sheet_id, name, *cases):
        action = self.operations["actions"]["creation.open_smart"]
        expected = self.operations["assertions"]["creation.smart_input_ready"]
        return {"id": sheet_id, "name": name, "rows": [list(sheet_source.HEADERS), *[
            [case_id, priority, "试点用例", "固定配置", f"1. {action}", f"1. {expected}", "", state, "本地离线", self.sample]
            for case_id, priority, state in cases]]}

    def test_intersects_module_and_priority_without_selecting_disabled_rows(self):
        result = sheet_source.select(self.snapshot, modules=["智能模块"], priorities=["P0", "P2"])
        self.assertEqual(list(result), ["TEST-FIRST"])
        self.assertEqual(list(sheet_source.select(self.snapshot)), ["TEST-FIRST", "TEST-SECOND", "TEST-THIRD"])
        self.assertTrue(pilot_actions.supports(result["TEST-FIRST"]))
        self.assertEqual(sheet_source.select(self.snapshot, modules=["智能模块"], priorities=["P2"]), {})
        with self.assertRaisesRegex(ValueError, "未找到模块"):
            sheet_source.select(self.snapshot, modules=["不存在模块"])

    def test_edited_expectation_requires_mapping_instead_of_reusing_the_old_assertion(self):
        original = sheet_source.select(self.snapshot)["TEST-FIRST"]
        self.snapshot["sheets"][0]["rows"][1][5] = "1. 出现新的结果。"
        edited = sheet_source.select(self.snapshot)["TEST-FIRST"]
        self.assertNotEqual(original["definition_sha256"], edited["definition_sha256"])
        self.assertIn("第 1 步", edited["automation_blocked"])
        self.assertFalse(pilot_actions.supports(edited))
        self.assertEqual(edited["steps"][0]["expect"], {"sheet.unmapped": "出现新的结果。"})

    def test_cloud_generation_is_excluded_from_the_offline_driver(self):
        self.snapshot["sheets"][0]["rows"][1][8] = "真实 AI 生成"
        result = sheet_source.select(self.snapshot)["TEST-FIRST"]
        self.assertIn("真实生成验收", result["automation_blocked"])
        self.assertFalse(pilot_actions.supports(result))

    def test_conflicting_ids_or_incomplete_numbered_steps_fail_validation(self):
        conflicting = deepcopy(self.snapshot)
        conflicting["sheets"][1]["rows"][1][0] = "TEST-FIRST"
        with self.assertRaisesRegex(ValueError, "用例编号无效或重复"):
            sheet_source.select(conflicting, modules=["智能模块"])
        self.snapshot["sheets"][0]["rows"][1][4] += " ｜ 2. 点击检查。"
        with self.assertRaisesRegex(ValueError, "步骤和预期结果数量不一致"):
            sheet_source.select(self.snapshot)

    def test_snapshot_and_selection_are_saved_as_report_evidence(self):
        cases = sheet_source.select(self.snapshot, priorities=["P0"])
        scope = {"module": [], "case": [], "priority": ["P0"]}
        with TemporaryDirectory() as temporary:
            report_dir = Path(temporary) / "run"
            qa.prepare(report_dir, cases, None, snapshot=self.snapshot, selection=scope)
            self.assertEqual(qa.load_json(report_dir / "sheet-snapshot.json"), self.snapshot)
            run = qa.load_json(report_dir / "run.json")
            self.assertEqual(run["case_source"]["sha256"], qa.content_id(self.snapshot))
            html = (report_dir / "index.html").read_text(encoding="utf-8")
            self.assertIn("飞书浏览器读回", html)
            self.assertIn("全部模块 · P0", html)


class FeishuApiTests(unittest.TestCase):
    def test_authentication_is_required_and_local_children_receive_no_api_secrets(self):
        with TemporaryDirectory() as temporary, patch.dict("os.environ", {}, clear=True):
            config = Path(temporary) / "gui-feishu.json"
            qa.write_json(config, {"schema_version": 1, "spreadsheet_token": "exampleSpreadsheet", "sheet_ids": ["first"]})
            with self.assertRaisesRegex(ValueError, "缺少飞书读取授权"):
                feishu_source.read_api(config)
        with patch.dict("os.environ", {"ORCA_QA_FEISHU_ACCESS_TOKEN": "opaque", "ORCA_QA_FEISHU_APP_SECRET": "opaque"}):
            child_env = runner.local_process_env()
            self.assertFalse(any(key.startswith("ORCA_QA_FEISHU_") for key in child_env))

    def test_api_maps_batch_results_by_sheet_id_and_preserves_revision(self):
        with TemporaryDirectory() as temporary, patch.dict("os.environ", {"ORCA_QA_FEISHU_ACCESS_TOKEN": "opaque"}):
            config = Path(temporary) / "gui-feishu.json"
            qa.write_json(config, {"schema_version": 1, "spreadsheet_token": "exampleSpreadsheet", "sheet_ids": ["first", "second"]})
            sheet_meta = {"data": {"sheets": [
                {"sheet_id": "second", "title": "高级", "grid_properties": {"row_count": 45}},
                {"sheet_id": "first", "title": "智能", "grid_properties": {"row_count": 40}}]}}
            sheet_header = list(sheet_source.HEADERS)
            values = {"data": {"revision": 18, "valueRanges": [
                {"range": "second!A1:J45", "values": [sheet_header]},
                {"range": "first!A1:J40", "values": [sheet_header]}]}}
            with patch("feishu_source.request_json", side_effect=[sheet_meta, values]) as source:
                snapshot = feishu_source.read_api(config)
            self.assertEqual([sheet["name"] for sheet in snapshot["sheets"]], ["智能", "高级"])
            self.assertEqual(snapshot["source"]["revision"], 18)
            query = parse_qs(urlsplit(source.call_args.args[1]).query)
            self.assertEqual(query["ranges"], ["first!A1:J40,second!A1:J45"])
            self.assertEqual(query["valueRenderOption"], ["ToString"])
            del values["data"]["valueRanges"][0]
            with patch("feishu_source.request_json", side_effect=[sheet_meta, values]):
                with self.assertRaisesRegex(ValueError, "缺少指定 Sheet"):
                    feishu_source.read_api(config)


if __name__ == "__main__":
    unittest.main()
