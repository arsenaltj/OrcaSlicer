import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest


SKILL = Path(__file__).resolve().parent.parent
RELATIVE_SKILL = Path(".agents", "skills", SKILL.name)
SESSION = "demo-session"


def quote(key, role, text):
    return {"id": key, "role": role, "text": text}


def item(key, state, text, *sources):
    return {"id": key, "state": state, "text": text, "quotes": list(sources)}


def finding(key, status, text, anchors=(), quotes=()):
    return {"id": key, "status": status, "finding": text, "evidence": list(anchors), "quotes": list(quotes)}


def group(status, what, before, after, reason, items, evidence):
    return dict(status=status, what=what, before=before, after=after, reason=reason,
                items=items, evidence=evidence)


class CommitReportTest(unittest.TestCase):
    def setUp(self):
        sandbox = TemporaryDirectory(prefix="orca commit report ")
        self.addCleanup(sandbox.cleanup)
        self.repo = Path(sandbox.name)
        destination = self.repo / RELATIVE_SKILL
        shutil.copytree(SKILL, destination, ignore=shutil.ignore_patterns("__pycache__", "test_*.py"))
        self.script = destination / "scripts" / "commit_report.py"
        self.output = self.repo / ".tmp/ai-commit-reports"
        self.git("init", "-q", "--template=")
        for key, value in (
            ("user.name", "Report Test"), ("user.email", "report-test@example.test"),
            ("commit.gpgsign", "false"), ("core.autocrlf", "false"),
        ):
            self.git("config", "--local", key, value)
        self.write(".gitignore", "/.tmp/\n")
        self.cli("install-hook")

    def run_process(self, args, payload=None, check=True, cwd=None):
        data = json.dumps(payload, ensure_ascii=False).encode("utf-8") if payload is not None else None
        env = {**os.environ, "PYTHONDONTWRITEBYTECODE": "1",
               "GIT_CONFIG_NOSYSTEM": "1", "GIT_CONFIG_GLOBAL": os.devnull}
        result = subprocess.run(args, cwd=cwd or self.repo, input=data, capture_output=True, env=env)
        if check and result.returncode:
            self.fail(result.stderr.decode("utf-8", errors="replace"))
        return result

    def git(self, *args):
        return self.run_process(["git", *args]).stdout.decode("utf-8").strip()

    def cli(self, *args, payload=None, check=True, cwd=None):
        return self.run_process([sys.executable, str(self.script), *args], payload, check, cwd)

    def json_cli(self, *args, payload=None):
        return json.loads(self.cli(*args, payload=payload).stdout)

    def write(self, path, data):
        target = self.repo / path
        target.write_bytes(data.encode("utf-8") if isinstance(data, str) else data)

    def record(self, turn, quotes, items, key=None):
        payload = {"title": "模型导入交互", "quotes": quotes, "items": items}
        args = ["--record", key] if key else []
        return self.json_cli("record", "--session", SESSION, "--turn", turn, *args, payload=payload)

    def commit(self, message, record=None, marked=True, *options):
        args = ["--trailer", "AI-Assisted: yes"] if marked else []
        if record:
            args += ["--trailer", f"AI-Report-Record: {record}"]
        self.git("commit", "-qm", message, *args, *options)
        return self.git("rev-parse", "HEAD")

    def html(self, sha):
        return (self.output / f"{sha}.html").read_text(encoding="utf-8")

    def snapshot(self, *args):
        return self.json_cli("inspect", *args)

    def snapshot_payload(self, revision, *args):
        snapshot = self.snapshot(*args)
        return {key: snapshot[key] for key in ("base", "tree", "digest")} | {"revision": revision}

    def demo_commit(self):
        self.write("工作台 UI.py", "TIMEOUT = 12\nPREVIEW = 'empty'\n")
        self.git("add", ".gitignore", "工作台 UI.py")
        self.commit("初始导入行为", marked=False)
        self.assertFalse(list(self.output.glob("*.html")))
        first = self.record("turn-1", [
            quote("q1", "user", "导入超时先设成 12 秒。"),
            quote("q2", "codex", "可以顺手加一个自动重试按钮。"),
        ], [
            item("R1", "agreed", "导入超时 12 秒", "q1"),
            item("R3", "proposed", "增加自动重试按钮", "q2"),
        ])
        record = first["record"]
        latest = self.record("turn-2", [quote("q3", "user",
            "改成 8 秒。这个提交里恢复上一次预览，导出调整放下一笔。先不加自动重试按钮。"
        )], [
            item("R1", "agreed", "导入超时改为 8 秒", "q3"),
            item("R2", "agreed", "恢复上一次预览", "q3"),
            item("R3", "declined", "增加自动重试按钮", "q2", "q3"),
            item("R4", "agreed", "调整导出行为", "q3"),
        ], record)
        self.write("工作台 UI.py", "TIMEOUT = 8\nPREVIEW = 'empty'\n")
        self.write("retry.py", 'AUTO_RETRY = True\nLABEL = "<script>fixture()</script>"\n')
        self.write("test_timeout.py", "assert TIMEOUT == 8\n")
        self.git("add", "工作台 UI.py", "retry.py", "test_timeout.py")
        snapshot = self.snapshot()
        anchors = {file["new_path"]: file["anchors"] for file in snapshot["files"]}
        payload = {key: snapshot[key] for key in ("base", "tree", "digest")}
        payload.update(revision=latest["revision"], batch="第一笔 · 导入超时及预览恢复", requirements=[
            finding("R1", "met", "导入超时由 12 秒调整为 8 秒。", anchors["工作台 UI.py"]),
            finding("R2", "missing", "预览仍从空状态开始，提交未包含恢复上一次预览的逻辑。", anchors["工作台 UI.py"]),
            finding("R4", "later", "聊天将导出调整安排在下一笔。", quotes=["q3"]),
        ], changes=[
            group("agreed", "缩短导入超时", "等待 12 秒。", "等待 8 秒。",
                  "对应用户把超时改成 8 秒的决定。", ["R1"], anchors["工作台 UI.py"]),
            group("extra", "加入并启用自动重试", "无自动重试配置。", "自动重试默认开启。",
                  "这是 Codex 提过的方案，用户随后明确要求先不加。", ["R3"], anchors["retry.py"]),
            group("support", "添加超时回归检查", "没有 8 秒回归断言。", "测试断言超时为 8 秒。",
                  "验证已约定的 8 秒超时。", ["R1"], anchors["test_timeout.py"]),
        ])
        self.cli("review", "--record", record, payload=payload)
        self.write("工作台 UI.py", "UNSTAGED_SHOULD_STAY_OUT = True\n")
        sha = self.commit("调整工作台导入超时", record)
        return sha, record, latest["revision"]

    def test_reports_the_gap_between_conversation_and_actual_commit(self):
        sha, record, revision = self.demo_commit()
        page = self.html(sha)
        for text in (
            sha, "恢复上一次预览", "未实现", "超出讨论", "必要配套", "其他约定批次",
            "TIMEOUT = 12", "TIMEOUT = 8", "工作台 UI.py", "AUTO_RETRY = True",
            "可以顺手加一个自动重试按钮。", "&lt;script&gt;fixture()&lt;/script&gt;",
            'href="#quote-q3"', 'id="quote-q3"', 'id="f1-h1"',
        ):
            self.assertIn(text, page)
        self.assertNotIn("<script>fixture()</script>", page)
        self.assertNotIn("UNSTAGED_SHOULD_STAY_OUT", page)
        self.assertLess(page.index("偏差与缺口"), page.index("需求逐项核对"))
        self.record("turn-3", [quote("q4", "user", "现在继续下一笔。")], [], record)
        self.cli("render", "--commit", sha)
        self.assertEqual(page, self.html(sha))
        self.assertEqual(self.json_cli("show", "--record", record)["revision"], revision + 1)

    def test_manual_commits_and_amend_preserve_snapshot_identity(self):
        first, record, revision = self.demo_commit()
        self.write("export.py", "EXPORT = 2\n")
        self.git("add", "export.py")
        snapshot = self.snapshot()
        anchors = snapshot["files"][0]["anchors"]
        payload = self.snapshot_payload(revision)
        payload.update(requirements=[
            finding("R1", "later", "上一笔已核对。", quotes=["q3"]),
            finding("R2", "missing", "此提交也没有恢复预览的代码。"),
            finding("R4", "met", "新增第二版导出逻辑。", anchors),
        ], changes=[group("agreed", "新增导出", "无 V2。", "增加 V2。", "对应导出要求。", ["R4"], anchors)])
        self.cli("review", "--record", record, payload=payload)
        self.write("export.py", "EXPORT = 3\n")
        self.git("add", "export.py")
        second = self.commit("人工提交导出", record)
        self.assertIn("与暂存时的核对有差异", self.html(second))
        self.assertIn("EXPORT = 3", self.html(second))
        self.assertNotIn("EXPORT = 2", self.html(second))
        self.assertNotIn("AUTO_RETRY = True", self.html(second))
        self.assertIn("超出讨论", self.html(first))
        payload.update(self.snapshot_payload(revision, "--amend"))
        payload["requirements"][2]["finding"] = "新增第三版导出逻辑。"
        payload["changes"][0]["after"] = "增加 V3。"
        self.cli("review", "--amend", "--record", record, payload=payload)
        self.git("commit", "--amend", "-qm", "调整导出提交", "--trailer", "AI-Assisted: yes",
                 "--trailer", f"AI-Report-Record: {record}")
        amended = self.git("rev-parse", "HEAD")
        self.assertNotEqual(amended, second)
        self.assertIn("新增第三版导出逻辑", self.html(amended))
        self.assertIn("与暂存时的核对有差异", self.html(second))
        self.cli("review", "--commit", second, "--record", record, payload=payload)
        self.assertIn("新增第三版导出逻辑", self.html(second))

    def test_missing_chat_can_be_linked_and_reviewed_after_commit(self):
        self.git("add", ".gitignore")
        sha = self.commit("人工提交")
        self.assertIn("待关联聊天", self.html(sha))
        self.assertIn("空树", self.html(sha))
        note = self.record("turn-1", [quote("q1", "user", "把临时输出目录加入忽略。")],
                           [item("R1", "agreed", "忽略临时输出", "q1")])
        self.cli("render", "--commit", sha, "--record", note["record"])
        self.assertIn("待核对", self.html(sha))
        self.assertIn("把临时输出目录加入忽略", self.html(sha))
        payload = self.snapshot_payload(note["revision"], "--commit", sha)
        payload.update(requirements=[finding("R1", "met", "忽略生效。", ["f1-h1"])], changes=[])
        rejected = self.cli("review", "--commit", sha, "--record", note["record"], payload=payload, check=False)
        self.assertEqual(1, rejected.returncode)
        self.assertIn("尚未反查", rejected.stderr.decode("utf-8"))
        payload["changes"].append(group("agreed", "忽略临时输出", "可暂存", "被忽略", "对应原话",
                                        ["R1"], ["f1", "f1-h1"]))
        self.cli("review", "--commit", sha, "--record", note["record"], payload=payload)
        self.assertIn("忽略生效。", self.html(sha))
        self.assertNotIn("待关联聊天", self.html(sha))

    def test_new_chat_revision_invalidates_a_staged_review(self):
        self.git("add", ".gitignore")
        note = self.record("turn-1", [quote("q1", "user", "记一下，暂时在讨论。")], [])
        payload = self.snapshot_payload(note["revision"])
        payload.update(requirements=[], changes=[
            group("unknown", "忽略临时输出", "可暂存", "被忽略", "待核实范围", [], ["f1", "f1-h1"])
        ])
        self.cli("review", "--record", note["record"], payload=payload)
        self.record("turn-2", [quote("q2", "user", "暂时不要改忽略配置。")], [], note["record"])
        sha = self.commit("改忽略配置", note["record"])
        self.assertIn("与暂存时的核对有差异", self.html(sha))
        self.assertIn("暂时不要改忽略配置", self.html(sha))

    def test_rename_binary_and_type_change_are_rendered(self):
        self.write("rename.txt", "same\n")
        self.write("image.bin", b"\0old")
        self.write("delete.txt", "will be removed\n")
        self.write("type.txt", "will become a symbolic link\n")
        self.git("add", ".gitignore", "rename.txt", "image.bin", "delete.txt", "type.txt")
        self.commit("基线", marked=False)
        self.write("image.bin", b"\0new")
        self.git("add", "image.bin")
        self.git("mv", "rename.txt", "rename to.txt")
        self.git("rm", "delete.txt")
        inode = self.git("rev-parse", "HEAD:rename.txt")
        self.git("update-index", "--cacheinfo", f"120000,{inode},type.txt")
        page = self.html(self.commit("调整不同类型的文件"))
        for text in ("重命名", "rename.txt → rename to.txt", "二进制", "类型变化", "will be removed"):
            self.assertIn(text, page)

    def test_merge_committed_with_markers_compares_with_its_first_parent(self):
        self.git("add", ".gitignore")
        self.commit("基线", marked=False)
        main = self.git("branch", "--show-current")
        self.git("checkout", "-qb", "feature")
        self.write("feature.py", "def new_feature(): return True\n")
        self.git("add", "feature.py")
        second_parent = self.commit("模型功能", marked=False)
        self.git("checkout", "-q", main)
        self.write("first-parent.py", "def main_change(): return True\n")
        self.git("add", "first-parent.py")
        first_parent = self.commit("主线功能", marked=False)
        self.git("merge", "--no-commit", "--no-ff", "feature")
        report = self.html(self.commit("本地合并"))
        self.assertIn(first_parent, report)
        self.assertIn("new_feature()", report)
        self.assertNotIn(second_parent, report)
        self.assertNotIn("main_change()", report)

    def test_installer_leaves_an_existing_hook_and_configured_path(self):
        path = Path(self.cli("install-hook").stdout.decode("utf-8").strip())
        path.write_text("#!/bin/sh\n# existing hook\n", encoding="utf-8")
        installed = self.cli("install-hook", check=False)
        self.assertEqual(installed.returncode, 1)
        self.assertIn("existing hook", path.read_text(encoding="utf-8"))
        self.git("config", "core.hooksPath", ".custom-hooks")
        installed = self.cli("install-hook", check=False)
        self.assertEqual(installed.returncode, 1)
        self.assertFalse((self.repo / ".custom-hooks").exists())

    def test_codex_hooks_expose_only_local_record_ids_for_that_session(self):
        other = self.json_cli("record", "--session", "other-session", payload={
            "title": "其他聊天", "quotes": [quote("q1", "user", "other-chat-text")],
        })
        note = self.record("turn-1", [quote("q1", "user", "original-chat-text")], [])
        for name in ("UserPromptSubmit", "SessionStart"):
            wire = {"hook_event_name": name, "cwd": str(self.repo / ".agents"),
                    "session_id": SESSION, "turn_id": "turn-2", "prompt": "unrelated-raw-prompt"}
            response = self.json_cli("codex-hook", payload=wire)["hookSpecificOutput"]
            context = response["additionalContext"]
            self.assertIn("turn-2", context)
            self.assertIn(note["record"], context)
            for value in (other["record"], "other-chat-text", "original-chat-text", wire["prompt"]):
                self.assertNotIn(value, context)


if __name__ == "__main__":
    unittest.main()
