"""Validate a Codex PR review handoff without running or changing product code.

The parent agent launches the expert, reports in the conversation, and posts via
its existing GitHub tool. This helper fixes versions and validates the resulting
receipts; it is not a GitHub event listener or proof of a UI message by itself.
Standard library only. All generated evidence stays under .tmp/dev/pr-review/.
"""
from __future__ import annotations

import argparse
from fnmatch import fnmatchcase
import hashlib
from html import escape
import json
from pathlib import Path
import re
import subprocess
import sys
from urllib.parse import quote


HTML_REPORT_NAME = "pr_check_report.html"
MODULES = ("library", "smart_creation", "advanced_creation", "workbench", "slicing", "printing")
RULE_FILES = (
    "AGENTS.md", ".agents/skills/independent-pr-review/SKILL.md",
    ".agents/skills/independent-pr-review/agents/openai.yaml",
    ".agents/skills/independent-pr-review/references/modules.md",
    ".agents/skills/independent-pr-review/references/handoff.md",
    "scripts/pr_review_handoff.py", "Docs/architecture/review-map.json",
    "Docs/coordination/architecture-review.md", "Docs/coordination/team-integration-sop.md",
)


class StaleReview(ValueError):
    pass


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def git(root: Path, *args: str) -> bytes:
    result = subprocess.run(["git", "-C", str(root), *args], capture_output=True, timeout=60)
    if result.returncode:
        raise ValueError(f"Git {args[0]} failed; verify the requested objects and repository")
    return result.stdout


def read_json(path: Path) -> dict:
    value = json.loads(path.read_text(encoding="utf-8-sig"))
    if not isinstance(value, dict):
        raise ValueError("Expected a JSON object")
    return value


def write_json(path: Path, value: dict) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_suffix(path.suffix + ".new")
    temporary.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    temporary.replace(path)


def text(value: object, label: str) -> str:
    if not isinstance(value, str) or not value.strip():
        raise ValueError(f"Missing {label}")
    return value


def sha(value: object) -> str:
    if not isinstance(value, str) or not re.fullmatch(r"[0-9a-f]{40}", value):
        raise ValueError("Expected a complete Git SHA")
    return value


def pr_identity(pr: dict) -> dict:
    url = text(pr.get("html_url"), "PR html_url")
    match = re.fullmatch(r"https://github\.com/([A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+)/pull/([1-9][0-9]*)", url)
    if not match or pr.get("number") != int(match[2]):
        raise ValueError("PR URL and number do not match")
    if pr.get("base", {}).get("repo", {}).get("full_name") != match[1]:
        raise ValueError("PR base repository does not match its URL")
    return {"repo": match[1], "number": int(match[2]), "url": url,
            "base": sha(pr.get("base", {}).get("sha")),
            "head": sha(pr.get("head", {}).get("sha"))}


def rules_digest(root: Path) -> str:
    parts = []
    for name in RULE_FILES:
        file = root / name
        if file.is_symlink() or not file.resolve().is_relative_to(root.resolve()) or not file.is_file():
            raise ValueError(f"Review rule missing or outside repository: {name}")
        parts.extend((name.encode(), b"\0", file.read_bytes(), b"\0"))
    return digest(b"".join(parts))


def worktree_digest(root: Path) -> str:
    parts = [git(root, "rev-parse", "HEAD"), git(root, "status", "--porcelain=v1", "-z")]
    for extra in ((), ("--cached",)):
        parts.append(git(root, "diff", "--no-ext-diff", "--no-textconv", "--binary", *extra, "HEAD", "--"))
    for entry in git(root, "ls-files", "--others", "--exclude-standard", "-z").split(b"\0"):
        if entry:
            file = root / entry.decode("utf-8")
            if file.is_symlink() or not file.resolve().is_relative_to(root.resolve()):
                raise ValueError("Untracked symlink cannot be fingerprinted safely")
            parts.extend((entry, digest(file.read_bytes()).encode()))
    return digest(b"\0".join(parts))


def safe_evidence(root: Path, path: Path) -> Path:
    path = path.resolve()
    if not path.is_relative_to((root / ".tmp/dev/pr-review").resolve()):
        raise ValueError("Review evidence must stay under .tmp/dev/pr-review/")
    if not path.is_relative_to(root.resolve()):
        raise ValueError("Review evidence directory resolves outside this repository")
    return path


def prepare(root: Path, pr: dict, session: str, mode: str = "live") -> tuple[Path, dict]:
    candidate = pr_identity(pr)
    text(session, "current conversation reference")
    if mode == "live" and pr.get("state") != "open":
        raise ValueError("Live review requires an open PR; use replay for historical review")
    for key in ("base", "head"):
        resolved = git(root, "rev-parse", "--verify", candidate[key] + "^{commit}").decode().strip()
        if resolved != candidate[key]:
            raise ValueError("Candidate commit identity mismatch")
    candidate["rules"] = rules_digest(root)
    candidate["merge_base"] = git(root, "merge-base", candidate["base"], candidate["head"]).decode().strip()
    current_tree = worktree_digest(root)
    # Cache the immutable PR candidate, not unrelated local progress edits.
    key = digest(json.dumps([candidate, mode], sort_keys=True).encode())
    directory = safe_evidence(root, root / ".tmp/dev/pr-review" / candidate["repo"].replace("/", "-") /
                              str(candidate["number"]) / key)
    packet = directory / "packet.json"
    if packet.exists():
        state = read_json(packet)
        if state["candidate"] != candidate or state["mode"] != mode:
            raise ValueError("Existing review packet identity mismatch")
        if state["status"] == "running":
            if state["worktree"] != current_tree:
                state.update(status="stale", failure="Working tree changed during expert review")
                write_json(packet, state)
                raise StaleReview(state["failure"])
            if state["session"] != session:
                raise ValueError("This candidate already has a running expert in another parent conversation")
        if state["status"] == "stale":
            state["status"] = "reviewed" if state.get("result") and state.get("report_sha") else "prepared"
            for field in ("session_report", "pr_receipt", "failure"):
                state.pop(field, None)
        # Completed reviews read fixed Git objects. A later unrelated local edit
        # must not launch another expert; guard this delivery from its new start.
        state["worktree"] = current_tree
        if state["session"] != session:
            # Results can be reused, but each parent conversation must report them.
            state["session"] = session
            state.pop("session_report", None)
            if state.get("status") == "complete":
                state["status"] = "reviewed"
        write_json(packet, state)
        return packet, state
    changed = git(root, "diff", "--name-only", "--no-renames", "-z",
                  candidate["base"] + "..." + candidate["head"], "--").decode().split("\0")
    changed = [path for path in changed if path]
    capabilities = read_json(root / "Docs/architecture/review-map.json").get("landscape", {}).get("capabilities", [])
    hints = [item["id"] for item in capabilities if any(
        fnmatchcase(path, pattern) or path.startswith(pattern.rstrip("/") + "/")
        for path in changed for pattern in item.get("paths", []))]
    state = {"schema": 1, "root": str(root.resolve()), "candidate": candidate, "session": session,
             "mode": mode, "status": "prepared", "worktree": current_tree,
             "changed_paths": changed, "capability_hints": hints}
    write_json(packet, state)
    return packet, state


def fresh(root: Path, state: dict, pr: dict | None = None) -> None:
    if rules_digest(root) != state["candidate"]["rules"]:
        raise StaleReview("Review rules changed; prepare a new review")
    if worktree_digest(root) != state["worktree"]:
        raise StaleReview("Working tree changed during review; report and prepare again")
    if pr is not None:
        current = pr_identity(pr)
        if any(current[key] != state["candidate"][key] for key in current):
            raise StaleReview("PR base/head or identity changed; review the new candidate")
        if state["mode"] == "live" and pr.get("state") != "open":
            raise StaleReview("PR is no longer open")


def start(state: dict, agent_id: str) -> None:
    text(agent_id, "actual expert agent ID")
    if state["status"] not in ("prepared", "failed"):
        raise ValueError("Review already started; reuse its result or report its failure")
    state.update(status="running", agent_id=agent_id, review_worktree=state["worktree"])
    for key in ("result", "report_sha", "html_sha", "session_report", "pr_receipt", "failure"):
        state.pop(key, None)


def strings(value: object, label: str, required: bool = False) -> list:
    if not isinstance(value, list) or (required and not value):
        raise ValueError(f"Expected {label} list")
    for item in value:
        text(item, label)
    return value


def validate_result(root: Path, state: dict, result: dict) -> None:
    if state["status"] != "running" or result.get("agent_id") != state.get("agent_id"):
        raise ValueError("Result must come from the recorded running expert")
    for key in ("base", "head", "rules"):
        if result.get(key) != state["candidate"][key]:
            raise StaleReview("Expert result belongs to a different candidate or rules")
    if result.get("outcome") != "completed":
        raise ValueError("Expert did not complete; record fail instead")
    text(result.get("summary"), "review summary")
    strings(result.get("gaps"), "evidence gaps")
    modules = result.get("modules")
    if (not isinstance(modules, list) or any(not isinstance(m, dict) for m in modules) or
            sorted(m.get("id", "") for m in modules) != sorted(MODULES)):
        raise ValueError("Each of the six business modules must be classified exactly once")
    for module in modules:
        if module.get("impact") not in ("direct", "indirect", "unaffected"):
            raise ValueError("Unknown module impact")
        text(module.get("reason"), "module impact reason")
        strings(module.get("checks"), "module checks", module["impact"] != "unaffected")
        strings(module.get("evidence"), "module evidence")
        strings(module.get("gaps"), "module gaps")
    findings = result.get("findings")
    if not isinstance(findings, list):
        raise ValueError("Expected findings list, including an empty list for zero findings")
    ids = set()
    for finding in findings:
        if not isinstance(finding, dict):
            raise ValueError("Expected a finding object")
        identifier = finding.get("id", "")
        if not re.fullmatch(rf"PR{state['candidate']['number']}-[0-9]{{3,}}", identifier) or identifier in ids:
            raise ValueError("Findings require unique stable PR-numbered IDs")
        ids.add(identifier)
        if finding.get("severity") not in ("P0", "P1", "P2", "P3"):
            raise ValueError("Unknown severity")
        for name in ("title", "trigger", "cause", "impact", "minimal_change", "validation", "blocking_reason"):
            text(finding.get(name), name)
        if not isinstance(finding.get("blocking_recommendation"), bool):
            raise ValueError("Blocking recommendation must be boolean")
        if finding.get("disposition") not in ("待开发者决定", "本次修", "先验证", "延期", "反证关闭"):
            raise ValueError("Unknown developer disposition")
        if finding["disposition"] != "待开发者决定":
            text(finding.get("decision_evidence"), "existing developer decision reference")
        strings(finding.get("modules"), "finding modules", True)
        if not set(finding["modules"]).issubset(MODULES + ("engineering",)):
            raise ValueError("Unknown finding module")
        path = text(finding.get("path"), "repository-relative source path")
        if path.startswith(("/", "\\", "-")) or any(part in ("", ".", "..") for part in path.split("/")) or ":" in path or "\\" in path:
            raise ValueError("Unsafe finding path")
        side = finding.get("side")
        if side not in ("base", "head"):
            raise ValueError("Finding side must be base or head")
        source = git(root, "show", state["candidate"][side] + ":" + path).splitlines()
        line = finding.get("line")
        if type(line) is not int or not 1 <= line <= len(source):
            raise ValueError("Finding line must exist in the specified candidate source")
        evidence = finding.get("evidence")
        if not isinstance(evidence, list) or not evidence:
            raise ValueError("Finding evidence is required")
        for item in evidence:
            if not isinstance(item, dict) or item.get("kind") not in ("source", "matched_test", "gui", "device", "hypothesis"):
                raise ValueError("Unknown evidence kind")
            text(item.get("detail"), "evidence detail")


def marker(state: dict) -> str:
    c = state["candidate"]
    return f"<!-- codex-pr-review:{c['repo']}#{c['number']}:{c['base']}:{c['head']}:{c['rules']}:{state['mode']} -->"


def source_link(candidate: dict, finding: dict) -> str:
    path = quote(finding["path"], safe="/")
    return f"https://github.com/{candidate['repo']}/blob/{candidate[finding['side']]}/{path}#L{finding['line']}"


def module_details(module: dict) -> str:
    details = module["checks"] + module["evidence"] + ["待验证：" + gap for gap in module["gaps"]]
    return "; ".join(details) or "无额外项"


def finding_details(f: dict) -> list[tuple[str, str]]:
    disposition = "依据：" + f["decision_evidence"] if f.get("decision_evidence") else (
        "可选择本次修／先验证／延期／反证关闭；未委托执行。")
    return [
        ("触发条件", f["trigger"]), ("原因", f["cause"]),
        ("证据", "; ".join(f"[{e['kind']}] {e['detail']}" for e in f["evidence"])),
        ("影响", f["impact"]), ("最小修改建议", f["minimal_change"]),
        ("验证建议", f["validation"]),
        ("阻塞建议", ("建议阻塞" if f["blocking_recommendation"] else "不建议阻塞") + "；" + f["blocking_reason"]),
        ("开发者处置", f["disposition"] + "。" + disposition),
    ]


def render(state: dict, result: dict) -> str:
    c = state["candidate"]
    lines = [marker(state), "# 独立专家 PR 审查" + ("（历史回放）" if state["mode"] == "replay" else ""),
             f"PR：{c['url']}", f"base：`{c['base']}`", f"head：`{c['head']}`",
             f"规则摘要：`{c['rules']}`", f"专家：`{state['agent_id']}`",
             f"结果：审查完成，发现 {len(result['findings'])} 项。", result["summary"],
             "", "## 模块覆盖", "", "| 模块 | 影响与理由 | 核对路径、证据及缺口 |", "| --- | --- | --- |"]
    for module in result["modules"]:
        cells = (module["id"], module["impact"] + "：" + module["reason"], module_details(module))
        lines.append("| " + " | ".join(cell.replace("|", "\\|").replace("\n", "<br>") for cell in cells) + " |")
    lines.extend(("", "## 逐条发现", ""))
    if not result["findings"]:
        lines.append("范围内未发现可确认的具体问题；这不代表未验证场景已验收。")
    for f in sorted(result["findings"], key=lambda item: (item["severity"], item["id"])):
        source = source_link(c, f)
        lines.extend((f"### {f['id']} · {f['severity']} · {f['title']}", "",
                      f"- 位置：[{f['path']}:{f['line']}]({source})（{f['side']}）；模块：{', '.join(f['modules'])}",
                      *(f"- {label}：{value}" for label, value in finding_details(f)), ""))
    lines.extend(("", "## 证据缺口", "", *["- " + gap for gap in result["gaps"]]))
    if not result["gaps"]:
        lines.append("未额外记录缺口；证据类型仍按各项标注。")
    lines.extend(("", "审查仅核对候选与既有证据，未代修或补做构建／测试。合入阻塞由非作者评审按既有标准确认。", ""))
    return "\n".join(lines)


def render_html(state: dict, result: dict) -> str:
    c = state["candidate"]
    title = "独立专家 PR 审查" + ("（历史回放）" if state["mode"] == "replay" else "")
    content = [f"<title>{title} · #{c['number']}</title>", """<style>
:root { color-scheme: light dark; }
body { font: 16px/1.55 system-ui, sans-serif; margin: 0 auto; max-width: 68rem; padding: 1.5rem; }
p, dd, td { overflow-wrap: anywhere; white-space: pre-wrap; }
code { overflow-wrap: anywhere; }
table { width: 100%; border-collapse: collapse; }
th, td { border-bottom: 1px solid GrayText; text-align: left; vertical-align: top; padding: .45rem; }
article { border: 1px solid GrayText; border-radius: .5rem; margin: 1rem 0; padding: 0 1rem; }
dt { font-weight: 600; }
dd { margin: 0 0 .6rem; }
</style></head><body><main>""", f"<h1>{title}</h1>",
               f"<p><a href='{escape(c['url'])}'>PR #{c['number']}</a> · {escape(c['repo'])}</p>",
               "<dl>"]
    for label, value in (("base", c["base"]), ("head", c["head"]), ("规则摘要", c["rules"]), ("专家", state["agent_id"])):
        content.append(f"<dt>{label}</dt><dd><code>{escape(value)}</code></dd>")
    content.extend(("</dl>", f"<p><strong>发现 {len(result['findings'])} 项</strong></p>", f"<p>{escape(result['summary'])}</p>",
                    "<h2>模块覆盖</h2><table><thead><tr><th>模块</th><th>影响与理由</th><th>核对路径、证据及缺口</th></tr></thead><tbody>"))
    for module in result["modules"]:
        cells = (module["id"], module["impact"] + "：" + module["reason"], module_details(module))
        content.append("<tr>" + "".join(f"<td>{escape(cell)}</td>" for cell in cells) + "</tr>")
    content.append("</tbody></table><h2>逐条发现</h2>")
    if not result["findings"]:
        content.append("<p>已检查范围内无可确认的问题。证据缺口列于下方。</p>")
    for f in sorted(result["findings"], key=lambda item: (item["severity"], item["id"])):
        location = f"{f['path']}:{f['line']}"
        content.extend((f"<article><h3>{escape(f['id'])} · {escape(f['severity'])} · {escape(f['title'])}</h3>",
                        f"<p><a href='{escape(source_link(c, f))}'>{escape(location)}</a>（{escape(f['side'])}） · "
                        f"{escape(', '.join(f['modules']))}</p>", "<dl>"))
        content.extend(f"<dt>{label}</dt><dd>{escape(value)}</dd>" for label, value in finding_details(f))
        content.append("</dl></article>")
    content.append("<h2>证据缺口</h2>")
    if result["gaps"]:
        content.extend(("<ul>", *(f"<li>{escape(gap)}</li>" for gap in result["gaps"]), "</ul>"))
    else:
        content.append("<p>未额外记录缺口。证据类型按各项标注。</p>")
    content.append("<p>审查范围为候选与既有证据。合入阻塞由非作者评审按既有标准确认。</p></main></body></html>")
    return "\n".join(['<!doctype html><html lang="zh-CN"><head><meta charset="utf-8">',
                       '<meta name="viewport" content="width=device-width, initial-scale=1">', *content, ""])


def collect(root: Path, packet: Path, state: dict, result: dict) -> None:
    fresh(root, state)
    validate_result(root, state, result)
    report = render(state, result)
    html = render_html(state, result)
    (packet.parent / "report.md").write_bytes(report.encode("utf-8"))
    (packet.parent / HTML_REPORT_NAME).write_bytes(html.encode("utf-8"))
    state.update(status="reviewed", result=result, report_sha=digest(report.encode()), html_sha=digest(html.encode()))


def report_sha(packet: Path, state: dict) -> str:
    value = digest((packet.parent / "report.md").read_bytes())
    if value != state.get("report_sha"):
        raise ValueError("Rendered report changed; do not attest or publish it")
    return value


def html_sha(packet: Path, state: dict) -> str:
    value = digest((packet.parent / HTML_REPORT_NAME).read_bytes())
    if value != state.get("html_sha"):
        raise ValueError("HTML report changed; deliver the verified artifact")
    return value


def session_reported(packet: Path, state: dict, session: str, report_hash: str, html_hash: str) -> None:
    if state["status"] not in ("reviewed", "complete") or session != state["session"]:
        raise ValueError("Current parent conversation must share the HTML report first")
    if report_sha(packet, state) != report_hash or html_sha(packet, state) != html_hash:
        raise ValueError("Report hash does not match")
    state["session_report"] = {"session": session, "sha": report_hash, "html_sha": html_hash}


def pr_recorded(root: Path, packet: Path, state: dict, pr: dict, receipt: dict) -> None:
    fresh(root, state, pr)
    expected = {"session": state["session"], "sha": report_sha(packet, state), "html_sha": html_sha(packet, state)}
    if state.get("session_report") != expected:
        raise ValueError("Share the HTML report in the current conversation before syncing the PR")
    c = state["candidate"]
    comment_id = receipt.get("id")
    if type(comment_id) is not int or comment_id < 1:
        raise ValueError("Expected an actual GitHub issue comment receipt")
    if (receipt.get("issue_url") != f"https://api.github.com/repos/{c['repo']}/issues/{c['number']}" or
            receipt.get("html_url") != c["url"] + f"#issuecomment-{comment_id}"):
        raise ValueError("Comment receipt belongs to a different PR")
    if not isinstance(receipt.get("body"), str) or digest(receipt["body"].encode()) != state["report_sha"]:
        raise ValueError("PR readback must contain the identical full report")
    state.update(status="complete", pr_receipt={"id": comment_id, "url": receipt["html_url"],
                                                "sha": state["report_sha"]})
    state.pop("failure", None)


def check(root: Path, packet: Path, state: dict, pr: dict, receipt: dict) -> None:
    if state["status"] != "complete":
        raise ValueError("Review handoff is incomplete")
    previous = state.get("pr_receipt", {}).get("id")
    if receipt.get("id") != previous:
        raise ValueError("Read back the recorded PR comment")
    pr_recorded(root, packet, state, pr, receipt)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("prepare", "start", "collect", "session-reported", "pr-recorded", "check", "fail"))
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--packet", type=Path)
    parser.add_argument("--pr-json", type=Path)
    parser.add_argument("--session")
    parser.add_argument("--mode", choices=("live", "replay"), default="live")
    parser.add_argument("--agent-id")
    parser.add_argument("--result", type=Path)
    parser.add_argument("--report-sha")
    parser.add_argument("--html-sha")
    parser.add_argument("--receipt", type=Path)
    parser.add_argument("--reason")
    args = parser.parse_args(argv)
    root = args.root.resolve()
    state = None
    packet = None
    try:
        if args.command == "prepare":
            if args.pr_json is None:
                raise ValueError("--pr-json is required")
            packet, state = prepare(root, read_json(args.pr_json), args.session, args.mode)
        else:
            if args.packet is None:
                raise ValueError("--packet is required")
            packet = safe_evidence(root, args.packet)
            state = read_json(packet)
            if state["root"] != str(root):
                raise ValueError("Packet belongs to a different repository checkout")
            fresh(root, state)
            if args.command == "start":
                start(state, args.agent_id)
            elif args.command == "collect":
                if args.result is None:
                    raise ValueError("--result is required")
                collect(root, packet, state, read_json(args.result))
            elif args.command == "session-reported":
                session_reported(packet, state, args.session, args.report_sha, args.html_sha)
            elif args.command in ("pr-recorded", "check"):
                if args.pr_json is None or args.receipt is None:
                    raise ValueError("--pr-json and --receipt readbacks are required")
                action = pr_recorded if args.command == "pr-recorded" else check
                action(root, packet, state, read_json(args.pr_json), read_json(args.receipt))
            elif args.command == "fail":
                state.update(status="failed", failure=text(args.reason, "failure reason"))
            write_json(packet, state)
        print(json.dumps({"packet": str(packet), "status": state["status"],
                          "agent_id": state.get("agent_id"), "candidate": state["candidate"],
                          "report_sha": state.get("report_sha"), "html_sha": state.get("html_sha"),
                          "report_html": str(packet.parent / HTML_REPORT_NAME) if state.get("html_sha") else None,
                          "pr_receipt": state.get("pr_receipt")}, ensure_ascii=False))
        return 0
    except (ValueError, OSError, KeyError, TypeError, subprocess.TimeoutExpired) as exc:
        if state is not None and packet is not None and (isinstance(exc, StaleReview) or args.command in ("pr-recorded", "check")):
            state.update(status="stale" if isinstance(exc, StaleReview) else "failed", failure=str(exc))
            write_json(packet, state)
        print(json.dumps({"status": "stale" if isinstance(exc, StaleReview) else "failed", "reason": str(exc)}, ensure_ascii=False), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
