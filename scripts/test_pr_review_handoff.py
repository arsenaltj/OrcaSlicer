"""Offline regressions using real Git objects; receipts here are test fixtures."""
from __future__ import annotations

from copy import deepcopy
from contextlib import redirect_stdout, redirect_stderr
import io
import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

import pr_review_handoff as review


class HandoffTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.root = Path(self.directory.name).resolve()
        self.environment = dict(os.environ, GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM="1", GIT_TERMINAL_PROMPT="0")
        self.git("init", "-q")
        self.git("config", "user.name", "Review Test")
        self.git("config", "user.email", "review-test@example.invalid")
        self.git("config", "core.autocrlf", "false")
        self.write(".gitignore", "/.tmp/\n")
        for name in review.RULE_FILES:
            self.write(name, "rule\n")
        self.write("Docs/architecture/review-map.json", json.dumps({"landscape": {"capabilities": [
            {"id": "shared_text", "paths": ["shared/*"]},
            {"id": "asset", "paths": ["assets/"]}]}}))
        self.write("shared/text.cpp", "original\n")
        self.write("assets/old.cpp", "asset\n")
        self.git("add", ".")
        self.git("commit", "-qm", "base")
        self.base = self.git("rev-parse", "HEAD").strip()
        self.write("shared/text.cpp", "original\nchanged\n")
        self.git("mv", "assets/old.cpp", "assets/new.cpp")
        self.git("add", ".")
        self.git("commit", "-qm", "candidate")
        self.head = self.git("rev-parse", "HEAD").strip()
        self.pr = {"html_url": "https://github.com/example/slicer/pull/95", "number": 95, "state": "open",
                   "base": {"sha": self.base, "repo": {"full_name": "example/slicer"}}, "head": {"sha": self.head}}
        self.packet, self.state = review.prepare(self.root, self.pr, "parent-conversation")

    def git(self, *args):
        return subprocess.check_output(["git", "-C", str(self.root), *args], stderr=subprocess.DEVNULL, env=self.environment).decode()

    def write(self, name, content):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8")

    def result(self, findings=False):
        result = {key: self.state["candidate"][key] for key in ("base", "head", "rules")}
        result.update(agent_id="actual-child-1", outcome="completed", summary="shared text review",
                      modules=[], findings=[], gaps=["GUI not observed"])
        for module in review.MODULES:
            affected = module in ("smart_creation", "advanced_creation")
            result["modules"].append({"id": module, "impact": "indirect" if affected else "unaffected",
                                      "reason": "shared text consumer" if affected else "no relevant dependency",
                                      "checks": ["input retention, result identity, cancellation"] if affected else [],
                                      "evidence": ["shared/text.cpp:2"] if affected else [], "gaps": []})
        if findings:
            result["findings"] = [{"id": "PR95-001", "severity": "P2", "title": "late result replaces input",
                "modules": ["smart_creation", "advanced_creation"], "path": "shared/text.cpp", "line": 2, "side": "head",
                "trigger": "edit while waiting", "cause": "candidate lacks an identity check", "impact": "user input lost",
                "evidence": [{"kind": "source", "detail": "head shared/text.cpp:2"}],
                "minimal_change": "check revision", "validation": "delay result and change input",
                "blocking_recommendation": False, "blocking_reason": "developer to decide", "disposition": "待开发者决定"}]
        return result

    def collected(self, findings=False):
        review.start(self.state, "actual-child-1")
        result = self.result(findings)
        review.collect(self.root, self.packet, self.state, result)
        return result

    def receipt(self):
        return {"id": 123, "html_url": self.pr["html_url"] + "#issuecomment-123",
                "issue_url": "https://api.github.com/repos/example/slicer/issues/95",
                "body": (self.packet.parent / "report.md").read_text(encoding="utf-8")}

    def acknowledge(self):
        review.session_reported(self.packet, self.state, self.state["session"],
                                self.state["report_sha"], self.state["html_sha"])

    def complete(self):
        self.acknowledge()
        review.pr_recorded(self.root, self.packet, self.state, self.pr, self.receipt())
        review.check(self.root, self.packet, self.state, self.pr, self.receipt())

    def test_full_handoff_has_same_findings_and_does_not_change_candidate(self):
        before = review.worktree_digest(self.root)
        self.collected(True)
        self.complete()
        self.assertEqual(self.state["status"], "complete")
        report = self.receipt()["body"]
        for expected in ("PR95-001", "edit while waiting", "user input lost", "check revision", "delay result and change input"):
            self.assertIn(expected, report)
        self.assertEqual(before, review.worktree_digest(self.root))
        self.assertEqual(self.git("rev-parse", "HEAD").strip(), self.head)

    def test_zero_findings_still_requires_both_deliveries(self):
        self.collected()
        self.assertIn("发现 0 项", self.receipt()["body"])
        self.assertIn("GUI not observed", self.receipt()["body"])
        html = (self.packet.parent / "pr_check_report.html").read_text(encoding="utf-8")
        self.assertIn("发现 0 项", html)
        self.assertIn("GUI not observed", html)
        with self.assertRaises(ValueError):
            review.check(self.root, self.packet, self.state, self.pr, self.receipt())
        self.complete()

    def test_cannot_sync_before_current_conversation_report(self):
        self.collected()
        with self.assertRaises(ValueError):
            review.pr_recorded(self.root, self.packet, self.state, self.pr, self.receipt())

    def test_session_receipt_cannot_use_other_conversation_or_content(self):
        self.collected()
        session, report_hash, html_hash = (self.state[key] for key in ("session", "report_sha", "html_sha"))
        for attempt in (("other", report_hash, html_hash), (session, "wrong", html_hash),
                        (session, report_hash, "wrong")):
            with self.assertRaises(ValueError):
                review.session_reported(self.packet, self.state, *attempt)

    def test_html_report_contains_escaped_findings_and_fixed_source_links(self):
        review.start(self.state, "actual-child-1")
        result = self.result(True)
        result["findings"][0]["title"] = "<script>untrusted</script> & finding"
        review.collect(self.root, self.packet, self.state, result)
        html = (self.packet.parent / "pr_check_report.html").read_text(encoding="utf-8")
        for value in ("PR95-001", self.base, self.head, "actual-child-1", "shared/text.cpp#L2",
                      "edit while waiting", "user input lost", "check revision", "GUI not observed",
                      "&lt;script&gt;untrusted&lt;/script&gt; &amp; finding", "待开发者决定"):
            self.assertIn(value, html)
        self.assertNotIn("<script>", html)
        self.complete()

    def test_cli_exposes_html_artifact_and_accepts_its_delivery_receipt(self):
        review.start(self.state, "actual-child-1")
        review.write_json(self.packet, self.state)
        result_file = self.packet.parent / "expert-result.json"
        review.write_json(result_file, self.result(True))
        common = ["--root", str(self.root), "--packet", str(self.packet)]
        output = io.StringIO()
        with redirect_stdout(output):
            self.assertEqual(review.main(["collect", *common, "--result", str(result_file)]), 0)
        delivery = json.loads(output.getvalue())
        self.assertEqual(Path(delivery["report_html"]), self.packet.parent / "pr_check_report.html")
        self.assertEqual(delivery["html_sha"], review.digest(Path(delivery["report_html"]).read_bytes()))
        with redirect_stdout(io.StringIO()):
            self.assertEqual(review.main(["session-reported", *common, "--session", self.state["session"],
                                          "--report-sha", delivery["report_sha"], "--html-sha", delivery["html_sha"]]), 0)
        saved = review.read_json(self.packet)
        self.assertEqual(saved["session_report"]["html_sha"], delivery["html_sha"])
        review.pr_recorded(self.root, self.packet, saved, self.pr, self.receipt())
        self.assertEqual(saved["status"], "complete")

    def test_changed_or_missing_html_cannot_complete_handoff(self):
        self.collected()
        path = self.packet.parent / "pr_check_report.html"
        original = path.read_bytes()
        path.write_bytes(original + b"modified")
        with self.assertRaisesRegex(ValueError, "HTML report changed"):
            self.acknowledge()
        path.write_bytes(original)
        self.complete()
        path.unlink()
        with self.assertRaises(FileNotFoundError):
            review.check(self.root, self.packet, self.state, self.pr, self.receipt())

    def test_other_pr_or_modified_body_is_rejected(self):
        self.collected(True)
        self.acknowledge()
        for key, value in (("id", True), ("html_url", "https://github.com/example/slicer/pull/96#issuecomment-123"),
                           ("issue_url", "https://api.github.com/repos/example/slicer/issues/96"), ("body", "summary only")):
            receipt = self.receipt()
            receipt[key] = value
            with self.assertRaises(ValueError):
                review.pr_recorded(self.root, self.packet, self.state, self.pr, receipt)

    def test_base_or_head_updates_invalidate_the_report(self):
        self.collected()
        self.acknowledge()
        for side, changed_sha in (("base", self.head), ("head", self.base)):
            pr = deepcopy(self.pr)
            pr[side]["sha"] = changed_sha
            with self.assertRaises(review.StaleReview):
                review.pr_recorded(self.root, self.packet, self.state, pr, self.receipt())

    def test_rule_change_requires_new_packet(self):
        self.write(".agents/skills/independent-pr-review/references/modules.md", "new shared rule\n")
        with self.assertRaises(review.StaleReview):
            review.fresh(self.root, self.state)
        packet, updated = review.prepare(self.root, self.pr, "parent-conversation")
        self.assertNotEqual(packet, self.packet)
        self.assertNotEqual(updated["candidate"]["rules"], self.state["candidate"]["rules"])

    def test_review_detects_tracked_and_untracked_changes_without_undoing_them(self):
        for name in ("shared/text.cpp", "new-source.cpp"):
            with self.subTest(name=name):
                self.write(name, "preserve concurrent edit\n")
                with self.assertRaises(review.StaleReview):
                    review.fresh(self.root, self.state)
                packet, state = review.prepare(self.root, self.pr, "parent-conversation")
                self.assertEqual(packet, self.packet)
                self.assertEqual(state["status"], "prepared")
                self.assertEqual((self.root / name).read_text(), "preserve concurrent edit\n")

    def test_running_expert_identity_and_versions_are_required(self):
        review.start(self.state, "actual-child-1")
        for key, value in (("agent_id", "author"), ("base", self.head), ("rules", "old"), ("outcome", "failed")):
            result = self.result()
            result[key] = value
            with self.assertRaises(ValueError):
                review.collect(self.root, self.packet, self.state, result)

    def test_two_creation_modes_must_be_classified_separately(self):
        review.start(self.state, "actual-child-1")
        result = self.result()
        result["modules"] = [m for m in result["modules"] if m["id"] != "advanced_creation"]
        with self.assertRaises(ValueError):
            review.collect(self.root, self.packet, self.state, result)
        result = self.result()
        result["modules"][1]["checks"] = []
        with self.assertRaises(ValueError):
            review.collect(self.root, self.packet, self.state, result)

    def test_finding_requires_actionable_evidence_and_candidate_source_line(self):
        review.start(self.state, "actual-child-1")
        for key, value in (("line", 999), ("path", "../secret"), ("minimal_change", ""), ("evidence", []), ("id", "F1")):
            result = self.result(True)
            result["findings"][0][key] = value
            with self.assertRaises(ValueError):
                review.collect(self.root, self.packet, self.state, result)

    def test_developer_deferral_can_be_preserved_without_becoming_a_gate(self):
        review.start(self.state, "actual-child-1")
        result = self.result(True)
        result["findings"][0].update(disposition="延期", decision_evidence="developer decision in original PR")
        review.collect(self.root, self.packet, self.state, result)
        self.complete()
        self.assertIn("延期", self.receipt()["body"])

    def test_cannot_invent_a_developer_decision(self):
        review.start(self.state, "actual-child-1")
        result = self.result(True)
        result["findings"][0]["disposition"] = "本次修"
        with self.assertRaises(ValueError):
            review.collect(self.root, self.packet, self.state, result)

    def test_rendered_report_cannot_change_after_collection(self):
        self.collected()
        (self.packet.parent / "report.md").write_text("silently omitted findings", encoding="utf-8")
        with self.assertRaises(ValueError):
            self.acknowledge()

    def test_same_candidate_reuses_packet_and_cannot_spawn_twice(self):
        review.start(self.state, "actual-child-1")
        review.write_json(self.packet, self.state)
        packet, existing = review.prepare(self.root, self.pr, "parent-conversation")
        self.assertEqual(packet, self.packet)
        self.assertEqual(existing["agent_id"], "actual-child-1")
        with self.assertRaises(ValueError):
            review.start(existing, "duplicate-child")

    def test_unrelated_progress_edit_does_not_spawn_another_expert(self):
        self.collected()
        self.complete()
        review.write_json(self.packet, self.state)
        self.write("Docs/progress.md", "new bookkeeping only\n")
        packet, state = review.prepare(self.root, self.pr, "parent-conversation")
        self.assertEqual(packet, self.packet)
        self.assertEqual(state["status"], "complete")
        self.assertEqual(state["agent_id"], "actual-child-1")
        self.assertEqual(state["review_worktree"], self.state["review_worktree"])
        review.fresh(self.root, state, self.pr)

    def test_running_candidate_changed_worktree_fails_then_allows_fresh_review(self):
        review.start(self.state, "actual-child-1")
        review.write_json(self.packet, self.state)
        self.write("shared/text.cpp", "concurrent edit\n")
        with self.assertRaises(review.StaleReview):
            review.prepare(self.root, self.pr, "parent-conversation")
        self.assertEqual(review.read_json(self.packet)["status"], "stale")
        packet, state = review.prepare(self.root, self.pr, "parent-conversation")
        self.assertEqual(state["status"], "prepared")
        review.start(state, "new-expert")
        self.assertEqual(state["agent_id"], "new-expert")

    def test_running_candidate_cannot_be_stolen_by_another_parent(self):
        review.start(self.state, "actual-child-1")
        review.write_json(self.packet, self.state)
        with self.assertRaises(ValueError):
            review.prepare(self.root, self.pr, "another-parent")

    def test_another_parent_must_report_even_when_expert_result_is_reused(self):
        self.collected()
        self.complete()
        review.write_json(self.packet, self.state)
        packet, state = review.prepare(self.root, self.pr, "another-parent")
        self.assertEqual(packet, self.packet)
        self.assertNotIn("session_report", state)
        self.assertEqual(state["status"], "reviewed")
        with self.assertRaises(ValueError):
            review.pr_recorded(self.root, packet, state, self.pr, self.receipt())
        review.session_reported(packet, state, "another-parent", state["report_sha"], state["html_sha"])
        review.pr_recorded(self.root, packet, state, self.pr, self.receipt())

    def test_capability_hints_include_both_sides_of_rename(self):
        self.assertEqual(set(self.state["capability_hints"]), {"shared_text", "asset"})
        self.assertIn("assets/old.cpp", self.state["changed_paths"])
        self.assertIn("assets/new.cpp", self.state["changed_paths"])

    def test_historical_pr_is_never_disguised_as_live(self):
        self.pr["state"] = "closed"
        with self.assertRaises(ValueError):
            review.prepare(self.root, self.pr, "parent-conversation")
        packet, state = review.prepare(self.root, self.pr, "parent-conversation", "replay")
        self.assertNotEqual(packet, self.packet)
        review.start(state, "actual-child-1")
        review.collect(self.root, packet, state, self.result())
        self.assertIn("历史回放", (packet.parent / "report.md").read_text(encoding="utf-8"))
        self.assertIn("历史回放", (packet.parent / "pr_check_report.html").read_text(encoding="utf-8"))

    def test_evidence_cannot_be_written_into_source(self):
        with self.assertRaises(ValueError):
            review.safe_evidence(self.root, self.root / "src/packet.json")

    def test_check_rejects_deleted_or_changed_remote_comment(self):
        self.collected()
        self.complete()
        receipt = self.receipt()
        receipt["body"] += "changed remotely"
        with self.assertRaises(ValueError):
            review.check(self.root, self.packet, self.state, self.pr, receipt)

    def test_cli_records_expert_failure_without_success_claim(self):
        review.write_json(self.packet, self.state)
        with redirect_stdout(io.StringIO()):
            code = review.main(["start", "--root", str(self.root), "--packet", str(self.packet), "--agent-id", "actual-child-1"])
        self.assertEqual(code, 0)
        with redirect_stdout(io.StringIO()):
            code = review.main(["fail", "--root", str(self.root), "--packet", str(self.packet), "--reason", "expert unavailable"])
        self.assertEqual(code, 0)
        state = review.read_json(self.packet)
        self.assertEqual(state["status"], "failed")
        self.assertNotIn("report_sha", state)

    def test_cli_failed_readback_revokes_complete_status_and_can_retry(self):
        self.collected()
        self.complete()
        review.write_json(self.packet, self.state)
        receipt = self.receipt()
        receipt["body"] = "remote comment was modified"
        pr_file, receipt_file = self.packet.parent / "pr.json", self.packet.parent / "comment.json"
        review.write_json(pr_file, self.pr)
        review.write_json(receipt_file, receipt)
        with redirect_stderr(io.StringIO()):
            code = review.main(["check", "--root", str(self.root), "--packet", str(self.packet),
                                "--pr-json", str(pr_file), "--receipt", str(receipt_file)])
        self.assertEqual(code, 1)
        failed = review.read_json(self.packet)
        self.assertEqual(failed["status"], "failed")
        review.pr_recorded(self.root, self.packet, failed, self.pr, self.receipt())
        self.assertEqual(failed["status"], "complete")

    def test_cli_pr_update_marks_old_packet_stale(self):
        self.collected()
        self.complete()
        review.write_json(self.packet, self.state)
        pr = deepcopy(self.pr)
        pr["head"]["sha"] = self.base
        pr_file, receipt_file = self.packet.parent / "pr.json", self.packet.parent / "comment.json"
        review.write_json(pr_file, pr)
        review.write_json(receipt_file, self.receipt())
        with redirect_stderr(io.StringIO()):
            code = review.main(["check", "--root", str(self.root), "--packet", str(self.packet),
                                "--pr-json", str(pr_file), "--receipt", str(receipt_file)])
        self.assertEqual(code, 1)
        self.assertEqual(review.read_json(self.packet)["status"], "stale")


if __name__ == "__main__":
    unittest.main()
